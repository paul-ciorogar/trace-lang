#ifndef LSP_SERVER_H
#define LSP_SERVER_H

#include "json.h"
#include "jsonrpc.h"
#include "../arena.h"
#include "../parse_tree.h"
#include "../parser.h"

// Arena sizes
#define TMP_ARENA_SIZE (1024 * 1024)  // 1MB for temporary allocations

// Document state (stored in linked list)
typedef struct LspDocument {
    char *uri;
    char *content;
    int version;
    struct LspDocument *next;

    // Cached parsing state (for performance)
    ParseTree *cached_tree;
    Parser *cached_parser;
    Arena *parse_arena;
    Arena *string_arena;

    // Debouncing for parsing operations
    long long last_change_time_ms;  // Timestamp of last change
    int parse_pending;               // 1 if parse is needed (for diagnostics, semantic tokens, etc.)
} LspDocument;

// LSP server state
typedef struct {
    Arena *temp_arena; // For temporary allocations during message processing
    int initialized;
    int shutdown_requested;

    // Document storage (linked list)
    LspDocument *documents_head;
    int document_count;
} LspServer;

// Server lifecycle
LspServer *lsp_server_create();
int lsp_server_run();
void lsp_server_shutdown(LspServer *server);

// Message handlers
void lsp_handle_message(LspServer *server, JsonRpcMessage *message);
void lsp_handle_initialize(LspServer *server, JsonRpcRequest *request);
void lsp_handle_initialized(LspServer *server, JsonRpcNotification *notification);
void lsp_handle_shutdown(LspServer *server, JsonRpcRequest *request);
void lsp_handle_exit(LspServer *server, JsonRpcNotification *notification);

// textDocument handlers
void lsp_handle_text_document_did_open(LspServer *server, JsonRpcNotification *notification);
void lsp_handle_text_document_did_change(LspServer *server, JsonRpcNotification *notification);
void lsp_handle_text_document_did_close(LspServer *server, JsonRpcNotification *notification);
void lsp_handle_text_document_semantic_tokens(LspServer *server, JsonRpcRequest *request);

// Document management
LspDocument *lsp_server_get_document(LspServer *server, const char *uri);
void lsp_server_add_document(LspServer *server, const char *uri, const char *content, int version);
void lsp_server_update_document(LspServer *server, const char *uri, const char *content, int version);
void lsp_server_remove_document(LspServer *server, const char *uri);

// Diagnostics
void lsp_publish_diagnostics(LspServer *server, const char *uri, const char *content);

// Parse tree caching
void lsp_ensure_document_parsed(LspDocument *doc);

// Debounced diagnostic publishing
void lsp_process_pending_diagnostics(LspServer *server);

#endif // LSP_SERVER_H
