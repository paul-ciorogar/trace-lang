#!/usr/bin/env python3
"""Decode the new semantic tokens output to verify all tokens are present"""

import json

# Read the actual output
with open('output.txt', 'r') as f:
    content = f.read()

# Extract the semantic tokens response
lines = content.split('\n')
for i, line in enumerate(lines):
    if '"textDocument/semanticTokens/full"' in content:
        # Find the response with the data
        if i > 0 and 'result' in line and 'data' in line:
            try:
                # Parse the JSON-RPC response
                response = json.loads(line)
                data = response['result']['data']
                break
            except:
                pass

# Token types from the legend
token_types = ["keyword", "function", "variable", "parameter", "number", "string", "comment", "operator", "type"]

# The source code
source = """greet: (name) {
\tprint("Hello, ")
\tprint(name)
\tprint("!\\n")
}

checkDay: (day) {
\treturn match day {
\t\t"Monday": true
\t\t"Tuesday": true
\t\t"Friday": false
\t\t_: false
\t}
}

main: () {
\tusername: "Alice"
\tgreet(username)
\tisMonday: checkDay("Monday")
\tisFriday: checkDay("Friday")
\tmatch isMonday {
\t\ttrue: print("It's a weekday\\n")
\t\tfalse: print("Not Monday\\n")
\t}
\tmatch isFriday {
\t\ttrue: print("TGIF!\\n")
\t\tfalse: print("Not Friday\\n")
\t}
}"""

# Split source into lines
lines = source.split('\n')

# Decode the semantic tokens
print("Decoded semantic tokens:")
print("-" * 80)

line = 0
column = 0
tokens = []

for i in range(0, len(data), 5):
    delta_line = data[i]
    delta_column = data[i + 1]
    length = data[i + 2]
    token_type_idx = data[i + 3]
    modifiers = data[i + 4]

    # Calculate absolute position
    if delta_line > 0:
        line += delta_line
        column = delta_column
    else:
        column += delta_column

    # Get the token text from source
    if line < len(lines):
        token_text = lines[line][column:column + length] if column + length <= len(lines[line]) else "?"
    else:
        token_text = "?"

    token_type = token_types[token_type_idx] if token_type_idx < len(token_types) else "unknown"
    mod_str = ""
    if modifiers & 0x01:
        mod_str += " [declaration]"
    if modifiers & 0x02:
        mod_str += " [readonly]"

    print(f"Line {line + 1:2d}, Col {column + 1:2d}: '{token_text:15s}' -> {token_type:10s}{mod_str}")
    tokens.append((line, column, token_text, token_type))

print("-" * 80)
print(f"Total tokens collected: {len(tokens)}")

# Check for the previously missing keywords
print("\n" + "=" * 80)
print("CHECKING PREVIOUSLY MISSING TOKENS:")
print("=" * 80)

missing = ["return", "match", "true", "false", "_"]
for word in missing:
    found = any(word in t[2] for t in tokens)
    status = "✓ FOUND" if found else "✗ MISSING"
    count = sum(1 for t in tokens if word in t[2])
    print(f"{status}: {word} (count: {count})")
