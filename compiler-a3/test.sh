#!/bin/bash

python3 -m venv venv
source venv/bin/activate
pip install antlr4-tools


antlr4 -v 4.13.2 -Dlanguage=Cpp -visitor -no-listener CSubset.g4
g++ -std=c++17 -w -I/usr/local/include/antlr4-runtime *.cpp     -L/usr/local/lib/ -lantlr4-runtime -pthread -o compiler.out





OUT="diffs_report.txt"
> "$OUT"

for i in 1 2 3 4 5; do
    echo "=====================================================" >> "$OUT"
    echo " input$i.txt " >> "$OUT"
    echo "=====================================================" >> "$OUT"

    LD_LIBRARY_PATH=/usr/local/lib ./compiler.out "sample_io/input$i.txt" >> "$OUT" 2>&1

    echo "" >> "$OUT"
    echo "----- log.txt vs sample_io/log$i.txt -----" >> "$OUT"
    diff -u3 log.txt "sample_io/log$i.txt" >> "$OUT"
    if [ $? -eq 0 ]; then
        echo "(no differences)" >> "$OUT"
    fi

    echo "" >> "$OUT"
    echo "----- error.txt vs sample_io/error$i.txt -----" >> "$OUT"
    diff -u3 error.txt "sample_io/error$i.txt" >> "$OUT"
    if [ $? -eq 0 ]; then
        echo "(no differences)" >> "$OUT"
    fi

    echo "" >> "$OUT"
    echo "" >> "$OUT"
done

echo "Done. Results saved to $OUT"



