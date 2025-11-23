#!/bin/sh
# Add 500ms delay before $/ping to allow debounce to trigger
(cat input.txt | head -n 7; sleep 0.6; cat input.txt | tail -n 7) | SURU_LOG_LEVEL=NONE timeout 5s ../../tmpbuild/suru lsp
