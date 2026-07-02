#!/bin/bash

g++ -std=c++17 -Wall -fsanitize=address,undefined -o symboltable main.cpp

if [ $? -ne 0 ]; then
    echo "Compilation failed."
    exit 1
fi

INPUT="sample_input.txt"
OUTPUT="my_output.txt"

if [ ! -f "$INPUT" ]; then
    echo "Input file '$INPUT' not found."
    exit 1
fi

./symboltable "$INPUT" "$OUTPUT"

if [ $? -ne 0 ]; then
    echo "Runtime error detected by sanitizer."
    exit 1
fi

echo "Done. Output written to $OUTPUT"