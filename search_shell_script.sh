#!/bin/bash

TARGET_DIR="HTU"

echo "Shell Search Simulator"
echo "Type 'Exit' to quit."

while true; do

    echo ""
    echo "Enter keyword: "
    read keyword

    if [ "$keyword" == "Exit" ]; then
        echo "Shutting down..."
        break
    fi

    echo "Scanning..."

    grep -rEoni "\b$keyword\b" "$TARGET_DIR" > matches.txt 2> error.log

    if cat error.log | grep "Permission denied"; then

        echo " >> Permission errors detected."
        echo " >> Fixing permissions..."

        chmod -R u+r "$TARGET_DIR"

        echo " >> Permissions fixed. Re-scanning..."

        grep -rEnoi "\b$keyword\b" "$TARGET_DIR" > matches.txt
    fi

    cat matches.txt

    count=$(wc -l < matches.txt)
    echo "Total Matches: $count"

    rm error.log matches.txt
    echo "Search Complete"

done