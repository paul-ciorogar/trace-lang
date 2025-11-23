#!/usr/bin/env python3
"""Decode semantic tokens to see what's being highlighted"""

# The semantic tokens data from the test
data = [0,0,5,1,1,0,0,5,2,0,0,8,4,2,0,1,1,5,1,0,0,0,5,2,0,0,6,9,5,0,1,1,5,1,0,0,0,5,2,0,0,6,4,2,0,1,1,5,1,0,0,0,5,2,0,0,6,5,5,0,3,0,8,1,1,0,0,8,2,0,0,11,3,2,0,1,14,3,2,0,1,2,8,5,0,1,2,9,5,0,1,2,8,5,0,5,0,4,1,1,0,0,4,2,0,1,1,8,2,1,0,0,8,2,0,0,10,7,5,0,1,1,5,1,0,0,0,5,2,0,0,6,8,2,0,1,1,8,2,1,0,0,8,2,0,0,10,8,1,0,0,0,8,2,0,0,9,8,5,0,1,1,8,2,1,0,0,8,2,0,0,10,8,1,0,0,0,8,2,0,0,9,8,5,0,1,7,8,2,0,1,8,5,1,0,0,0,5,2,0,0,6,18,5,0,1,9,5,1,0,0,0,5,2,0,0,6,14,5,0,2,7,8,2,0,1,8,5,1,0,0,0,5,2,0,0,6,9,5,0,1,9,5,1,0,0,0,5,2,0,0,6,14,5,0]

# Token types from the legend
token_types = ["keyword", "function", "variable", "parameter", "number", "string", "comment", "operator", "type"]

# The source code
source = """greet: (name) {
	print("Hello, ")
	print(name)
	print("!\\n")
}

checkDay: (day) {
	return match day {
		"Monday": true
		"Tuesday": true
		"Friday": false
		_: false
	}
}

main: () {
	username: "Alice"
	greet(username)
	isMonday: checkDay("Monday")
	isFriday: checkDay("Friday")
	match isMonday {
		true: print("It's a weekday\\n")
		false: print("Not Monday\\n")
	}
	match isFriday {
		true: print("TGIF!\\n")
		false: print("Not Friday\\n")
	}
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

# Now let's analyze what's missing
print("\n" + "=" * 80)
print("ANALYSIS: Looking for missing tokens")
print("=" * 80)

# Check if all identifiers, strings, keywords, etc. are covered
import re

print("\nAll words in source code:")
for i, line_text in enumerate(lines):
    words = re.findall(r'\b\w+\b', line_text)
    for word in words:
        # Check if this word is in our tokens
        found = any(t[0] == i and word in t[2] for t in tokens)
        status = "✓" if found else "✗"
        print(f"{status} Line {i + 1:2d}: {word}")
