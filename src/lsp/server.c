#include "server.h"
#include "../log.h"
#include "../parser.h"
#include "../string_storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <poll.h>
#include <unistd.h>

// ============================================================================
// JSON-RPC Error Codes (LSP Specification)
// ============================================================================

#define JSONRPC_ERR_METHOD_NOT_FOUND -32601
#define JSONRPC_ERR_INVALID_PARAMS -32602

// Debouncing configuration
#define PARSE_DEBOUNCE_MS 500 // 500ms delay before parsing after changes

// Poll timeout for main loop (in milliseconds)
// This determines how often we check for pending diagnostics when idle
#define POLL_TIMEOUT_MS 100 // Check every 100ms

// ============================================================================
// Utility Functions
// ============================================================================

static long long get_current_time_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

// ============================================================================
// Server lifecycle
// ============================================================================

LspServer *lsp_server_create() {
    LspServer *server = malloc(sizeof(LspServer));
    if (!server)
        return NULL;

    server->temp_arena = arena_create(TMP_ARENA_SIZE);
    server->initialized = 0;
    server->shutdown_requested = 0;

    // Initialize document storage (linked list)
    server->documents_head = NULL;
    server->document_count = 0;

    return server;
}

int lsp_server_run() {
    LspServer *server = lsp_server_create();
    if (!server) {
        log_error("LSP: Failed to create server");
        return 1;
    }

    log_info("LSP: Suru language server starting...");

    // Disable stdio buffering to prevent poll() from missing data
    // that's been read into FILE*'s internal buffer
    setvbuf(stdin, NULL, _IONBF, 0);

    int exit_requested = 0;

    // Setup poll() for non-blocking stdin monitoring
    // This allows us to process pending diagnostics even when no messages arrive
    struct pollfd fds[1];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;

    while (!exit_requested) {
        // Poll stdin with timeout to allow periodic background processing
        int poll_result = poll(fds, 1, POLL_TIMEOUT_MS);

        if (poll_result < 0) {
            // Error occurred
            log_error("LSP: poll() error, exiting");
            break;
        } else if (poll_result == 0) {
            // Timeout - no data available on stdin
            // Process any pending diagnostics that have exceeded their debounce delay
            lsp_process_pending_diagnostics(server);
            continue;
        }

        // Check for unrecoverable errors (but not POLLHUP - that can occur with piped input)
        if (fds[0].revents & (POLLERR | POLLNVAL)) {
            log_error("LSP: stdin error, exiting");
            break;
        }

        // Try to read if data is available
        if (fds[0].revents & POLLIN) {
            // Read message from stdin
            LspMessage *lsp_message = lsp_read_message(server->temp_arena);
            if (!lsp_message) {
                // EOF or read error
                // Only exit if POLLHUP is also set, indicating stdin is truly closed
                if (fds[0].revents & POLLHUP) {
                    log_info("LSP: End of input stream, exiting");
                    break;
                }
                // Otherwise, continue polling (might be transient issue)
                log_debug("LSP: Read returned NULL, continuing to poll");
                continue;
            }

            // Parse JSON-RPC message
            JsonRpcMessage *message = jsonrpc_parse_message(
                server->temp_arena,
                lsp_message->content,
                lsp_message->length);

            if (!message) {
                log_error("LSP: Failed to parse JSON-RPC message");
                // Clear temporary arena and continue
                arena_destroy(server->temp_arena);
                server->temp_arena = arena_create(TMP_ARENA_SIZE);
                continue;
            }

            // Check for exit notification
            if (message->type == JSONRPC_NOTIFICATION &&
                strcmp(message->as.notification.method, "exit") == 0) {
                exit_requested = 1;
            }

            // Handle message
            lsp_handle_message(server, message);

            // Process any pending diagnostics (after debounce delay)
            lsp_process_pending_diagnostics(server);

            // Clear temporary arena for next message
            arena_destroy(server->temp_arena);
            server->temp_arena = arena_create(TMP_ARENA_SIZE);
        }
    }

    log_info("LSP: Server shutting down");

    // Free all documents
    LspDocument *doc = server->documents_head;
    while (doc) {
        LspDocument *next = doc->next;
        free(doc->uri);
        free(doc->content);
        free(doc);
        doc = next;
    }

    arena_destroy(server->temp_arena);
    free(server);
    return 0;
}

void lsp_server_shutdown(LspServer *server) {
    server->shutdown_requested = 1;
}

// ============================================================================
// Message routing
// ============================================================================

void lsp_handle_message(LspServer *server, JsonRpcMessage *message) {
    switch (message->type) {
    case JSONRPC_REQUEST: {
        JsonRpcRequest *request = &message->as.request;
        const char *method = request->method;

        log_debug("LSP: Received request: %s", method);

        if (strcmp(method, "initialize") == 0) {
            lsp_handle_initialize(server, request);
        } else if (strcmp(method, "shutdown") == 0) {
            lsp_handle_shutdown(server, request);
        } else if (strcmp(method, "textDocument/semanticTokens/full") == 0) {
            lsp_handle_text_document_semantic_tokens(server, request);
        } else {
            log_debug("LSP: Unknown request method: %s", method);
            char *error = jsonrpc_serialize_error(
                server->temp_arena,
                JSONRPC_ERR_METHOD_NOT_FOUND,
                "Method not found",
                request->id);
            lsp_write_message(error);
        }
        break;
    }

    case JSONRPC_NOTIFICATION: {
        JsonRpcNotification *notification = &message->as.notification;
        const char *method = notification->method;

        log_debug("LSP: Received notification: %s", method);

        if (strcmp(method, "initialized") == 0) {
            lsp_handle_initialized(server, notification);
        } else if (strcmp(method, "exit") == 0) {
            lsp_handle_exit(server, notification);
        } else if (strcmp(method, "textDocument/didOpen") == 0) {
            lsp_handle_text_document_did_open(server, notification);
        } else if (strcmp(method, "textDocument/didChange") == 0) {
            lsp_handle_text_document_did_change(server, notification);
        } else if (strcmp(method, "textDocument/didClose") == 0) {
            lsp_handle_text_document_did_close(server, notification);
        } else {
            log_debug("LSP: Unknown notification: %s", method);
        }
        break;
    }

    case JSONRPC_RESPONSE:
        log_debug("LSP: Received response (unexpected from client)");
        break;

    case JSONRPC_ERROR:
        log_debug("LSP: Received error (unexpected from client)");
        break;
    }
}

// ============================================================================
// Lifecycle handlers
// ============================================================================

void lsp_handle_initialize(LspServer *server, JsonRpcRequest *request) {
    log_debug("LSP: Handling initialize request");

    // Build capabilities object
    JsonObject *capabilities = json_object_create(server->temp_arena);

    // textDocumentSync capability
    JsonObject *text_doc_sync = json_object_create(server->temp_arena);
    json_object_set(server->temp_arena, text_doc_sync, "openClose", json_bool(server->temp_arena, 1));
    json_object_set(server->temp_arena, text_doc_sync, "change", json_number(server->temp_arena, 1)); // Full sync
    json_object_set(server->temp_arena, capabilities, "textDocumentSync", json_object_value(server->temp_arena, text_doc_sync));

    // semanticTokensProvider capability
    JsonObject *semantic_tokens = json_object_create(server->temp_arena);

    // Define legend with token types
    JsonObject *legend = json_object_create(server->temp_arena);
    JsonArray *token_types = json_array_create(server->temp_arena);
    json_array_add(server->temp_arena, token_types, json_string(server->temp_arena, "keyword"));
    json_array_add(server->temp_arena, token_types, json_string(server->temp_arena, "function"));
    json_array_add(server->temp_arena, token_types, json_string(server->temp_arena, "variable"));
    json_array_add(server->temp_arena, token_types, json_string(server->temp_arena, "parameter"));
    json_array_add(server->temp_arena, token_types, json_string(server->temp_arena, "number"));
    json_array_add(server->temp_arena, token_types, json_string(server->temp_arena, "string"));
    json_array_add(server->temp_arena, token_types, json_string(server->temp_arena, "comment"));
    json_array_add(server->temp_arena, token_types, json_string(server->temp_arena, "operator"));
    json_array_add(server->temp_arena, token_types, json_string(server->temp_arena, "type"));
    json_object_set(server->temp_arena, legend, "tokenTypes", json_array(server->temp_arena, token_types));

    // Define token modifiers
    JsonArray *token_modifiers = json_array_create(server->temp_arena);
    json_array_add(server->temp_arena, token_modifiers, json_string(server->temp_arena, "declaration"));
    json_array_add(server->temp_arena, token_modifiers, json_string(server->temp_arena, "readonly"));
    json_object_set(server->temp_arena, legend, "tokenModifiers", json_array(server->temp_arena, token_modifiers));

    json_object_set(server->temp_arena, semantic_tokens, "legend", json_object_value(server->temp_arena, legend));
    json_object_set(server->temp_arena, semantic_tokens, "full", json_bool(server->temp_arena, 1));
    json_object_set(server->temp_arena, capabilities, "semanticTokensProvider", json_object_value(server->temp_arena, semantic_tokens));

    // Build result object
    JsonObject *result = json_object_create(server->temp_arena);
    json_object_set(server->temp_arena, result, "capabilities", json_object_value(server->temp_arena, capabilities));

    // Server info
    JsonObject *server_info = json_object_create(server->temp_arena);
    json_object_set(server->temp_arena, server_info, "name", json_string(server->temp_arena, "suru-lsp"));
    json_object_set(server->temp_arena, server_info, "version", json_string(server->temp_arena, "0.4.0"));
    json_object_set(server->temp_arena, result, "serverInfo", json_object_value(server->temp_arena, server_info));

    // Send response
    char *response = jsonrpc_serialize_response(
        server->temp_arena,
        json_object_value(server->temp_arena, result),
        request->id);
    lsp_write_message(response);

    log_debug("LSP: Initialize response sent");
}

void lsp_handle_initialized(LspServer *server, JsonRpcNotification *notification) {
    (void)notification; // Unused
    server->initialized = 1;
    log_debug("LSP: Server initialized");
}

void lsp_handle_shutdown(LspServer *server, JsonRpcRequest *request) {
    log_debug("LSP: Handling shutdown request");

    // Send null response
    char *response = jsonrpc_serialize_response(
        server->temp_arena,
        json_null(server->temp_arena),
        request->id);
    lsp_write_message(response);

    log_debug("LSP: Shutdown response sent");
}

void lsp_handle_exit(LspServer *server, JsonRpcNotification *notification) {
    (void)server;       // Unused
    (void)notification; // Unused
    log_debug("LSP: Handling exit notification");
}

// ============================================================================
// Document management
// ============================================================================

LspDocument *lsp_server_get_document(LspServer *server, const char *uri) {
    LspDocument *doc = server->documents_head;
    while (doc) {
        if (strcmp(doc->uri, uri) == 0) {
            return doc;
        }
        doc = doc->next;
    }
    return NULL;
}

void lsp_server_add_document(LspServer *server, const char *uri, const char *content, int version) {
    // Check if document already exists
    LspDocument *existing = lsp_server_get_document(server, uri);
    if (existing) {
        log_debug("LSP: Document already exists: %s", uri);
        return;
    }

    // Create new document
    LspDocument *doc = malloc(sizeof(LspDocument));
    if (!doc) {
        log_error("LSP: Failed to allocate document");
        return;
    }

    size_t uri_len = strlen(uri);
    doc->uri = malloc(uri_len + 1);
    if (!doc->uri) {
        free(doc);
        log_error("LSP: Failed to allocate document URI");
        return;
    }
    strcpy(doc->uri, uri);

    size_t content_len = strlen(content);
    doc->content = malloc(content_len + 1);
    if (!doc->content) {
        free(doc->uri);
        free(doc);
        log_error("LSP: Failed to allocate document content");
        return;
    }
    strcpy(doc->content, content);

    doc->version = version;
    doc->next = server->documents_head;

    // Initialize cached parsing state
    doc->cached_tree = NULL;
    doc->cached_parser = NULL;
    doc->parse_arena = NULL;
    doc->string_arena = NULL;

    // Initialize debouncing state
    doc->last_change_time_ms = get_current_time_ms();
    doc->parse_pending = 1; // New documents need parsing

    server->documents_head = doc;
    server->document_count++;

    log_debug("LSP: Document added: %s (version %d)", uri, version);
}

void lsp_server_update_document(LspServer *server, const char *uri, const char *content, int version) {
    LspDocument *doc = lsp_server_get_document(server, uri);
    if (!doc) {
        log_debug("LSP: Cannot update non-existent document: %s", uri);
        return;
    }

    // Free old content and allocate new
    free(doc->content);
    size_t content_len = strlen(content);
    doc->content = malloc(content_len + 1);
    if (!doc->content) {
        log_error("LSP: Failed to allocate updated content");
        return;
    }
    strcpy(doc->content, content);
    doc->version = version;

    // Invalidate cached parse tree
    if (doc->parse_arena) {
        arena_destroy(doc->parse_arena);
        doc->parse_arena = NULL;
    }
    if (doc->string_arena) {
        arena_destroy(doc->string_arena);
        doc->string_arena = NULL;
    }
    doc->cached_tree = NULL;
    doc->cached_parser = NULL;

    // Mark for debounced parsing
    doc->last_change_time_ms = get_current_time_ms();
    doc->parse_pending = 1;

    log_debug("LSP: Document updated: %s (version %d)", uri, version);
}

void lsp_server_remove_document(LspServer *server, const char *uri) {
    LspDocument **curr = &server->documents_head;
    while (*curr) {
        LspDocument *doc = *curr;
        if (strcmp(doc->uri, uri) == 0) {
            *curr = doc->next;

            // Clean up cached parsing state
            if (doc->parse_arena) {
                arena_destroy(doc->parse_arena);
            }
            if (doc->string_arena) {
                arena_destroy(doc->string_arena);
            }

            free(doc->uri);
            free(doc->content);
            free(doc);
            server->document_count--;
            log_debug("LSP: Document removed: %s", uri);
            return;
        }
        curr = &doc->next;
    }
    log_debug("LSP: Cannot remove non-existent document: %s", uri);
}

// ============================================================================
// textDocument handlers
// ============================================================================

void lsp_handle_text_document_did_open(LspServer *server, JsonRpcNotification *notification) {
    if (!notification->params || notification->params->type != JSON_OBJECT) {
        log_error("LSP: Invalid didOpen params");
        return;
    }

    JsonObject *params = notification->params->as.object_value;
    JsonValue *text_doc_val = json_object_get(params, "textDocument");

    if (!text_doc_val || text_doc_val->type != JSON_OBJECT) {
        log_error("LSP: Missing textDocument in didOpen");
        return;
    }

    JsonObject *text_doc = text_doc_val->as.object_value;
    JsonValue *uri_val = json_object_get(text_doc, "uri");
    JsonValue *text_val = json_object_get(text_doc, "text");
    JsonValue *version_val = json_object_get(text_doc, "version");

    if (!uri_val || uri_val->type != JSON_STRING ||
        !text_val || text_val->type != JSON_STRING ||
        !version_val || version_val->type != JSON_NUMBER) {
        log_error("LSP: Invalid textDocument fields in didOpen");
        return;
    }

    const char *uri = uri_val->as.string_value;
    const char *text = text_val->as.string_value;
    int version = (int)version_val->as.number_value;

    lsp_server_add_document(server, uri, text, version);

    // Diagnostics will be published after debounce delay (handled in main loop)
}

void lsp_handle_text_document_did_change(LspServer *server, JsonRpcNotification *notification) {
    if (!notification->params || notification->params->type != JSON_OBJECT) {
        log_error("LSP: Invalid didChange params");
        return;
    }

    JsonObject *params = notification->params->as.object_value;
    JsonValue *text_doc_val = json_object_get(params, "textDocument");
    JsonValue *content_changes_val = json_object_get(params, "contentChanges");

    if (!text_doc_val || text_doc_val->type != JSON_OBJECT ||
        !content_changes_val || content_changes_val->type != JSON_ARRAY) {
        log_error("LSP: Invalid didChange structure");
        return;
    }

    JsonObject *text_doc = text_doc_val->as.object_value;
    JsonValue *uri_val = json_object_get(text_doc, "uri");
    JsonValue *version_val = json_object_get(text_doc, "version");

    if (!uri_val || uri_val->type != JSON_STRING ||
        !version_val || version_val->type != JSON_NUMBER) {
        log_error("LSP: Invalid textDocument fields in didChange");
        return;
    }

    const char *uri = uri_val->as.string_value;
    int version = (int)version_val->as.number_value;

    // For full document sync (change = 1), we expect a single change with the full text
    JsonArray *content_changes = content_changes_val->as.array_value;
    if (content_changes->count == 0) {
        log_error("LSP: No content changes in didChange");
        return;
    }

    JsonValue *change_val = json_array_get(content_changes, 0);
    if (!change_val || change_val->type != JSON_OBJECT) {
        log_error("LSP: Invalid content change object");
        return;
    }

    JsonObject *change = change_val->as.object_value;
    JsonValue *text_val = json_object_get(change, "text");

    if (!text_val || text_val->type != JSON_STRING) {
        log_error("LSP: Missing text in content change");
        return;
    }

    const char *text = text_val->as.string_value;
    lsp_server_update_document(server, uri, text, version);

    // Diagnostics will be published after debounce delay (handled in main loop)
}

void lsp_handle_text_document_did_close(LspServer *server, JsonRpcNotification *notification) {
    if (!notification->params || notification->params->type != JSON_OBJECT) {
        log_error("LSP: Invalid didClose params");
        return;
    }

    JsonObject *params = notification->params->as.object_value;
    JsonValue *text_doc_val = json_object_get(params, "textDocument");

    if (!text_doc_val || text_doc_val->type != JSON_OBJECT) {
        log_error("LSP: Missing textDocument in didClose");
        return;
    }

    JsonObject *text_doc = text_doc_val->as.object_value;
    JsonValue *uri_val = json_object_get(text_doc, "uri");

    if (!uri_val || uri_val->type != JSON_STRING) {
        log_error("LSP: Invalid uri in didClose");
        return;
    }

    const char *uri = uri_val->as.string_value;
    lsp_server_remove_document(server, uri);

    // Clear diagnostics for the closed document (send empty diagnostics array)
    JsonArray *empty_diagnostics = json_array_create(server->temp_arena);
    JsonObject *diag_params = json_object_create(server->temp_arena);
    json_object_set(server->temp_arena, diag_params, "uri", json_string(server->temp_arena, uri));
    json_object_set(server->temp_arena, diag_params, "diagnostics", json_array(server->temp_arena, empty_diagnostics));

    char *clear_diag_notification = jsonrpc_serialize_notification(
        server->temp_arena,
        "textDocument/publishDiagnostics",
        json_object_value(server->temp_arena, diag_params));
    lsp_write_message(clear_diag_notification);
}

// ============================================================================
// Parse Tree Caching
// ============================================================================

void lsp_ensure_document_parsed(LspDocument *doc) {
    // If already cached, return immediately
    if (doc->cached_tree && doc->cached_parser) {
        return;
    }

    log_debug("LSP: Parsing document %s (cache miss)", doc->uri);

    // Create arenas for parsing
    doc->parse_arena = arena_create(1024 * 1024);  // 1MB for parsing
    doc->string_arena = arena_create(1024 * 1024); // 1MB for string storage
    StringStorage *strings = string_storage_init(doc->string_arena);

    // Parse the document
    Lexer *lexer = create_lexer(doc->parse_arena, strings, doc->content, strlen(doc->content));
    doc->cached_parser = create_parser(doc->parse_arena, lexer);
    doc->cached_tree = parse(doc->cached_parser);
}

// ============================================================================
// Diagnostics
// ============================================================================

// LSP Diagnostic Severity levels
#define DIAGNOSTIC_ERROR 1
#define DIAGNOSTIC_WARNING 2
#define DIAGNOSTIC_INFO 3
#define DIAGNOSTIC_HINT 4

// Maximum number of diagnostics to report per file
#define MAX_DIAGNOSTICS 100

void lsp_publish_diagnostics(LspServer *server, const char *uri, const char *content) {
    (void)content; // Unused - we use document cache instead
    log_debug("LSP: Publishing diagnostics for %s", uri);

    // Get the document and ensure it's parsed
    LspDocument *doc = lsp_server_get_document(server, uri);
    if (!doc) {
        log_error("LSP: Cannot publish diagnostics for non-existent document: %s", uri);
        return;
    }

    // Use cached parse tree (parse if not already cached)
    lsp_ensure_document_parsed(doc);
    Parser *parser = doc->cached_parser;

    // Convert parser errors to LSP diagnostics
    JsonArray *diagnostics = json_array_create(server->temp_arena);

    if (parser->errors && parser->errors->count > 0) {
        ParserError *error = parser->errors->head;
        int diagnostic_count = 0;

        while (error && diagnostic_count < MAX_DIAGNOSTICS) {
            // Create diagnostic object
            JsonObject *diagnostic = json_object_create(server->temp_arena);

            // Create range (LSP uses 0-based lines and columns)
            JsonObject *range = json_object_create(server->temp_arena);

            JsonObject *start = json_object_create(server->temp_arena);
            json_object_set(server->temp_arena, start, "line", json_number(server->temp_arena, error->line - 1));
            json_object_set(server->temp_arena, start, "character", json_number(server->temp_arena, error->column - 1));

            JsonObject *end = json_object_create(server->temp_arena);
            json_object_set(server->temp_arena, end, "line", json_number(server->temp_arena, error->line - 1));
            json_object_set(server->temp_arena, end, "character", json_number(server->temp_arena, error->column + 10)); // Approximate end

            json_object_set(server->temp_arena, range, "start", json_object_value(server->temp_arena, start));
            json_object_set(server->temp_arena, range, "end", json_object_value(server->temp_arena, end));

            // Set diagnostic fields
            json_object_set(server->temp_arena, diagnostic, "range", json_object_value(server->temp_arena, range));
            json_object_set(server->temp_arena, diagnostic, "severity", json_number(server->temp_arena, DIAGNOSTIC_ERROR));
            json_object_set(server->temp_arena, diagnostic, "source", json_string(server->temp_arena, "suru"));
            json_object_set(server->temp_arena, diagnostic, "message", json_string(server->temp_arena, error->message));

            json_array_add(server->temp_arena, diagnostics, json_object_value(server->temp_arena, diagnostic));

            error = error->next;
            diagnostic_count++;
        }

        // Add "too many errors" diagnostic if we hit the limit
        if (error != NULL && parser->errors->count > MAX_DIAGNOSTICS) {
            JsonObject *diagnostic = json_object_create(server->temp_arena);
            JsonObject *range = json_object_create(server->temp_arena);

            JsonObject *start = json_object_create(server->temp_arena);
            json_object_set(server->temp_arena, start, "line", json_number(server->temp_arena, 0));
            json_object_set(server->temp_arena, start, "character", json_number(server->temp_arena, 0));

            JsonObject *end = json_object_create(server->temp_arena);
            json_object_set(server->temp_arena, end, "line", json_number(server->temp_arena, 0));
            json_object_set(server->temp_arena, end, "character", json_number(server->temp_arena, 10));

            json_object_set(server->temp_arena, range, "start", json_object_value(server->temp_arena, start));
            json_object_set(server->temp_arena, range, "end", json_object_value(server->temp_arena, end));

            char msg[128];
            snprintf(msg, sizeof(msg), "Too many errors (%d total, showing first %d)",
                     parser->errors->count, MAX_DIAGNOSTICS);

            json_object_set(server->temp_arena, diagnostic, "range", json_object_value(server->temp_arena, range));
            json_object_set(server->temp_arena, diagnostic, "severity", json_number(server->temp_arena, DIAGNOSTIC_WARNING));
            json_object_set(server->temp_arena, diagnostic, "source", json_string(server->temp_arena, "suru"));
            json_object_set(server->temp_arena, diagnostic, "message", json_string(server->temp_arena, msg));

            json_array_add(server->temp_arena, diagnostics, json_object_value(server->temp_arena, diagnostic));
        }

        log_debug("LSP: Found %d diagnostics (reporting %d)", parser->errors->count, diagnostic_count);
    } else {
        log_debug("LSP: No diagnostics (document parsed successfully)");
    }

    // Build notification params
    JsonObject *params = json_object_create(server->temp_arena);
    json_object_set(server->temp_arena, params, "uri", json_string(server->temp_arena, uri));
    json_object_set(server->temp_arena, params, "diagnostics", json_array(server->temp_arena, diagnostics));

    // Serialize notification
    char *notification = jsonrpc_serialize_notification(
        server->temp_arena,
        "textDocument/publishDiagnostics",
        json_object_value(server->temp_arena, params));

    lsp_write_message(notification);

    // Note: Parse arenas are cached in the document and cleaned up on document update/remove
    log_debug("LSP: Diagnostics published");
}

// Process all documents with pending diagnostics (after debounce delay)
void lsp_process_pending_diagnostics(LspServer *server) {
    long long current_time = get_current_time_ms();

    LspDocument *doc = server->documents_head;
    while (doc) {
        if (doc->parse_pending) {
            long long elapsed = current_time - doc->last_change_time_ms;
            if (elapsed >= PARSE_DEBOUNCE_MS) {
                log_debug("LSP: Debounce delay elapsed for %s, publishing diagnostics", doc->uri);
                lsp_publish_diagnostics(server, doc->uri, doc->content);
                doc->parse_pending = 0;
            }
        }
        doc = doc->next;
    }
}

// ============================================================================
// Semantic Tokens
// ============================================================================

// Token type indices (must match legend order in initialize)
#define TOKEN_TYPE_KEYWORD 0
#define TOKEN_TYPE_FUNCTION 1
#define TOKEN_TYPE_VARIABLE 2
#define TOKEN_TYPE_PARAMETER 3
#define TOKEN_TYPE_NUMBER 4
#define TOKEN_TYPE_STRING 5
#define TOKEN_TYPE_COMMENT 6
#define TOKEN_TYPE_OPERATOR 7
#define TOKEN_TYPE_TYPE 8

// Token modifier flags
#define TOKEN_MOD_DECLARATION 0x01 // bit 0
#define TOKEN_MOD_READONLY 0x02    // bit 1

// Semantic token structure (before encoding)
typedef struct {
    int line;
    int column;
    int length;
    int token_type;
    int modifiers;
} SemanticToken;

// Compare function for qsort - sort by line, then column
static int compare_semantic_tokens(const void *a, const void *b) {
    const SemanticToken *ta = (const SemanticToken *)a;
    const SemanticToken *tb = (const SemanticToken *)b;

    if (ta->line != tb->line) {
        return ta->line - tb->line;
    }
    return ta->column - tb->column;
}

// Helper to check if a token type is a keyword
static int is_keyword_token(TokenType type) {
    return type == TOKEN_MODULE || type == TOKEN_IMPORT || type == TOKEN_EXPORT ||
           type == TOKEN_RETURN || type == TOKEN_MATCH || type == TOKEN_TYPE ||
           type == TOKEN_TRY || type == TOKEN_AND || type == TOKEN_OR ||
           type == TOKEN_NOT || type == TOKEN_TRUE || type == TOKEN_FALSE ||
           type == TOKEN_THIS || type == TOKEN_PARTIAL;
}

// Helper to check if a token type is a number
static int is_number_token(TokenType type) {
    return type == TOKEN_NUMBER || type == TOKEN_NUMBER_BINARY ||
           type == TOKEN_NUMBER_OCTAL || type == TOKEN_NUMBER_HEX ||
           type == TOKEN_NUMBER_FLOAT;
}

// Helper to check if a token type is a string
static int is_string_token(TokenType type) {
    return type == TOKEN_STRING || type == TOKEN_STRING_I_START ||
           type == TOKEN_STRING_I_END || type == TOKEN_STRING_I ||
           type == TOKEN_STRING_I_INDENT;
}

// Helper to check if a token type is a comment
static int is_comment_token(TokenType type) {
    return type == TOKEN_COMMENT || type == TOKEN_DOCUMENTATION;
}

// Helper to check if a token type is an operator
static int is_operator_token(TokenType type) {
    return type == TOKEN_COLON || type == TOKEN_SEMICOLON || type == TOKEN_COMMA ||
           type == TOKEN_DOT || type == TOKEN_PIPE || type == TOKEN_STAR ||
           type == TOKEN_LPAREN || type == TOKEN_RPAREN || type == TOKEN_LBRACE ||
           type == TOKEN_RBRACE || type == TOKEN_LBRACKET || type == TOKEN_RBRACKET ||
           type == TOKEN_LANGLE || type == TOKEN_RANGLE || type == TOKEN_PLUS ||
           type == TOKEN_MINUS;
}

// Helper to add a semantic token if the node has valid token info
static int try_add_semantic_token(ParseNode *node, Array *tokens, int token_type, int modifiers) {
    if (!node || !node->token.text) {
        return 0;
    }

    SemanticToken sem_token;
    sem_token.line = node->token.line - 1;     // LSP uses 0-based lines
    sem_token.column = node->token.column - 1; // LSP uses 0-based columns
    sem_token.length = (int)node->token.text->length;
    sem_token.token_type = token_type;
    sem_token.modifiers = modifiers;

    array_append(tokens, &sem_token);
    return 1;
}

// Walk parse tree and collect semantic tokens
static void collect_tokens_from_node(ParseTree *tree, int node_idx, Array *tokens) {
    if (node_idx < 0)
        return;

    ParseNode *node = get_node(tree, node_idx);
    if (!node)
        return;

    switch (node->type) {
    case NODE_FUNCTION_DECL: {
        // Function declaration - mark the function name (first child should be identifier)
        if (node->first_child >= 0) {
            ParseNode *name_node = get_node(tree, node->first_child);
            if (name_node && name_node->type == NODE_IDENTIFIER) {
                try_add_semantic_token(name_node, tokens, TOKEN_TYPE_FUNCTION, TOKEN_MOD_DECLARATION);
            }
        }
        break;
    }

    case NODE_VAR_DECL: {
        // Variable declaration - mark the variable name (first child should be identifier)
        if (node->first_child >= 0) {
            ParseNode *name_node = get_node(tree, node->first_child);
            if (name_node && name_node->type == NODE_IDENTIFIER) {
                try_add_semantic_token(name_node, tokens, TOKEN_TYPE_VARIABLE, TOKEN_MOD_DECLARATION);
            }
        }
        break;
    }

    case NODE_PARAM:
        // Parameter declaration
        if (node->token.type == TOKEN_IDENTIFIER) {
            try_add_semantic_token(node, tokens, TOKEN_TYPE_PARAMETER, TOKEN_MOD_DECLARATION);
        }
        break;

    case NODE_CALL_EXPR: {
        // Function call - mark the function name (first child should be identifier)
        if (node->first_child >= 0) {
            ParseNode *name_node = get_node(tree, node->first_child);
            if (name_node && name_node->type == NODE_IDENTIFIER) {
                try_add_semantic_token(name_node, tokens, TOKEN_TYPE_FUNCTION, 0);
            }
        }
        break;
    }

    case NODE_IDENTIFIER:
        // Standalone identifier - treat as variable reference
        try_add_semantic_token(node, tokens, TOKEN_TYPE_VARIABLE, 0);
        break;

        // Note: Strings and comments are collected from lexer tokens, not AST nodes

    default:
        // Numbers are preserved in AST as literals
        if (node->token.type != TOKEN_EOF && node->token.text) {
            if (is_number_token(node->token.type)) {
                try_add_semantic_token(node, tokens, TOKEN_TYPE_NUMBER, 0);
            }
        }
        break;
    }

    // Recursively process children
    int child_idx = node->first_child;
    while (child_idx >= 0) {
        collect_tokens_from_node(tree, child_idx, tokens);
        ParseNode *child = get_node(tree, child_idx);
        if (!child)
            break;
        child_idx = child->next_sibling;
    }
}

// Get token length for tokens that don't store text
static int get_token_length(TokenType type) {
    switch (type) {
    case TOKEN_MODULE:
        return 6;
    case TOKEN_IMPORT:
        return 6;
    case TOKEN_EXPORT:
        return 6;
    case TOKEN_RETURN:
        return 6;
    case TOKEN_MATCH:
        return 5;
    case TOKEN_FALSE:
        return 5;
    case TOKEN_TYPE:
        return 4;
    case TOKEN_TRUE:
        return 4;
    case TOKEN_THIS:
        return 4;
    case TOKEN_AND:
        return 3;
    case TOKEN_TRY:
        return 3;
    case TOKEN_NOT:
        return 3;
    case TOKEN_OR:
        return 2;
    case TOKEN_PARTIAL:
        return 7;
    case TOKEN_UNDERSCORE:
        return 1;
    case TOKEN_COLON:
        return 1;
    case TOKEN_SEMICOLON:
        return 1;
    case TOKEN_COMMA:
        return 1;
    case TOKEN_DOT:
        return 1;
    case TOKEN_PIPE:
        return 1;
    case TOKEN_STAR:
        return 1;
    case TOKEN_LPAREN:
        return 1;
    case TOKEN_RPAREN:
        return 1;
    case TOKEN_LBRACE:
        return 1;
    case TOKEN_RBRACE:
        return 1;
    case TOKEN_LBRACKET:
        return 1;
    case TOKEN_RBRACKET:
        return 1;
    case TOKEN_LANGLE:
        return 1;
    case TOKEN_RANGLE:
        return 1;
    case TOKEN_PLUS:
        return 1;
    case TOKEN_MINUS:
        return 1;
    default:
        return 0;
    }
}

// Collect semantic tokens from lexer (keywords, operators, strings, comments)
static void collect_tokens_from_lexer(Lexer *lexer, Array *tokens) {
    Token token;
    do {
        token = next_token(lexer);

        // Skip EOF and whitespace
        if (token.type == TOKEN_EOF) {
            break;
        }

        int token_type = -1;
        int length = 0;

        // Categorize token
        if (is_keyword_token(token.type)) {
            token_type = TOKEN_TYPE_KEYWORD;
        } else if (token.type == TOKEN_UNDERSCORE) {
            token_type = TOKEN_TYPE_KEYWORD; // Treat underscore as keyword
        } else if (is_operator_token(token.type)) {
            token_type = TOKEN_TYPE_OPERATOR;
        } else if (is_string_token(token.type)) {
            token_type = TOKEN_TYPE_STRING;
        } else if (is_comment_token(token.type)) {
            token_type = TOKEN_TYPE_COMMENT;
        }

        // Get token length
        if (token.text) {
            length = (int)token.text->length;
        } else {
            length = get_token_length(token.type);
        }

        // Add semantic token if we identified a type and have a valid length
        if (token_type >= 0 && length > 0) {
            SemanticToken sem_token;
            sem_token.line = token.line - 1;     // LSP uses 0-based lines
            sem_token.column = token.column - 1; // LSP uses 0-based columns
            sem_token.length = length;
            sem_token.token_type = token_type;
            sem_token.modifiers = 0;

            array_append(tokens, &sem_token);
        }
    } while (token.type != TOKEN_EOF);
}

void lsp_handle_text_document_semantic_tokens(LspServer *server, JsonRpcRequest *request) {
    log_debug("LSP: Handling textDocument/semanticTokens/full");

    // Extract URI from request params
    if (!request->params || request->params->type != JSON_OBJECT) {
        log_error("LSP: Invalid semanticTokens params");
        char *error = jsonrpc_serialize_error(server->temp_arena, JSONRPC_ERR_INVALID_PARAMS, "Invalid params", request->id);
        lsp_write_message(error);
        return;
    }

    JsonObject *params = request->params->as.object_value;
    JsonValue *text_doc_val = json_object_get(params, "textDocument");

    if (!text_doc_val || text_doc_val->type != JSON_OBJECT) {
        log_error("LSP: Missing textDocument in semanticTokens");
        char *error = jsonrpc_serialize_error(server->temp_arena, JSONRPC_ERR_INVALID_PARAMS, "Missing textDocument", request->id);
        lsp_write_message(error);
        return;
    }

    JsonObject *text_doc = text_doc_val->as.object_value;
    JsonValue *uri_val = json_object_get(text_doc, "uri");

    if (!uri_val || uri_val->type != JSON_STRING) {
        log_error("LSP: Invalid uri in semanticTokens");
        char *error = jsonrpc_serialize_error(server->temp_arena, JSONRPC_ERR_INVALID_PARAMS, "Invalid uri", request->id);
        lsp_write_message(error);
        return;
    }

    const char *uri = uri_val->as.string_value;

    // Get document and ensure it's parsed
    LspDocument *doc = lsp_server_get_document(server, uri);
    if (!doc) {
        log_error("LSP: Document not found for semanticTokens: %s", uri);
        char *error = jsonrpc_serialize_error(server->temp_arena, JSONRPC_ERR_INVALID_PARAMS, "Document not found", request->id);
        lsp_write_message(error);
        return;
    }

    // Use cached parse tree (parse if not already cached)
    lsp_ensure_document_parsed(doc);

    // Create temporary arenas for lexing pass
    Arena *lex_arena = arena_create(1024 * 1024);
    Arena *lex_string_arena = arena_create(1024 * 1024);
    StringStorage *strings = string_storage_init(lex_string_arena);

    // Collect semantic tokens
    Array *tokens = array_init(sizeof(SemanticToken));

    // First, collect tokens from lexer (keywords, operators, strings, comments)
    Lexer *lex_for_tokens = create_lexer(lex_arena, strings, doc->content, strlen(doc->content));
    collect_tokens_from_lexer(lex_for_tokens, tokens);

    // Then, collect semantic tokens from cached AST (identifiers, function names, etc.)
    ParseTree *tree = doc->cached_tree;
    if (tree && tree->root >= 0) {
        collect_tokens_from_node(tree, tree->root, tokens);
    } else {
        log_debug("LSP: No parse tree available for semantic tokens (lexer tokens still collected)");
    }

    // Sort tokens by position and encode
    JsonArray *encoded_data;
    if (tokens->length > 0) {
        // Collect all tokens into a contiguous buffer for sorting
        SemanticToken *sorted_tokens = malloc(tokens->length * sizeof(SemanticToken));
        for (size_t i = 0; i < tokens->length; i++) {
            SemanticToken *token = (SemanticToken *)array_get(tokens, i);
            sorted_tokens[i] = *token;
        }

        // Sort in place
        qsort(sorted_tokens, tokens->length, sizeof(SemanticToken), compare_semantic_tokens);

        // Encode directly from sorted buffer
        encoded_data = json_array_create(server->temp_arena);
        int prev_line = 0;
        int prev_column = 0;

        for (size_t i = 0; i < tokens->length; i++) {
            SemanticToken *token = &sorted_tokens[i];

            // Calculate deltas
            int delta_line = token->line - prev_line;
            int delta_column = (delta_line == 0) ? (token->column - prev_column) : token->column;

            // Add 5 integers: deltaLine, deltaStartChar, length, tokenType, tokenModifiers
            json_array_add(server->temp_arena, encoded_data, json_number(server->temp_arena, delta_line));
            json_array_add(server->temp_arena, encoded_data, json_number(server->temp_arena, delta_column));
            json_array_add(server->temp_arena, encoded_data, json_number(server->temp_arena, token->length));
            json_array_add(server->temp_arena, encoded_data, json_number(server->temp_arena, token->token_type));
            json_array_add(server->temp_arena, encoded_data, json_number(server->temp_arena, token->modifiers));

            // Update previous position
            prev_line = token->line;
            prev_column = token->column;
        }

        free(sorted_tokens);
    } else {
        // No tokens - return empty array
        encoded_data = json_array_create(server->temp_arena);
    }

    // Build response
    JsonObject *result = json_object_create(server->temp_arena);
    json_object_set(server->temp_arena, result, "data", json_array(server->temp_arena, encoded_data));

    char *response = jsonrpc_serialize_response(
        server->temp_arena,
        json_object_value(server->temp_arena, result),
        request->id);
    lsp_write_message(response);

    // Cleanup temporary arenas
    array_free(tokens);
    arena_destroy(lex_arena);
    arena_destroy(lex_string_arena);

    log_debug("LSP: Semantic tokens response sent");
}
