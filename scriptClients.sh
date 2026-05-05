#!/bin/bash

# Configuration
SERVER_EXEC="./server"
CLIENT_EXEC="./client"
NUM_CLIENTS=20

# Start Server
$SERVER_EXEC &
SERVER_PID=$!
sleep 1

echo "Launching $NUM_CLIENTS clients simultaneously..."

# Launch loop
for i in $(seq 1 $NUM_CLIENTS); do
    echo "Launching Client $i..."
    (

        echo "3"                 # Menu: Download
        echo "SBEE/SBEE.txt"     # Filename to download

        echo "2"                 # Menu: Upload
        echo "file_$i.txt"       # Filename
        echo "content"


        echo "1"                 # Menu: Search
        echo "school"

        # Keep connection alive briefly to finish download
        sleep 1

    ) | $CLIENT_EXEC > /dev/null 2>&1 &
done

# Wait for operations to settle
echo "Stress test in progress..."
sleep 5

# Hard Cleanup
echo "Cleaning up..."
pkill -f "$CLIENT_EXEC"
kill $SERVER_PID 2>/dev/null
pkill -P $SERVER_PID # Kill any child processes

echo "Test Complete. Results in server_log.csv."