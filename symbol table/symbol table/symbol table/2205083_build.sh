#!/bin/bash

g++ -std=c++17 -Wall -fsanitize=address,undefined -o symboltable Main.cpp


INPUT="online_input.txt"
OUTPUT="online_output.txt"



./symboltable "$INPUT" "$OUTPUT"

