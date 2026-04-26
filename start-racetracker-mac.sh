#!/bin/bash
# TBS RaceTracker Pro — Mac Starter
# Öffnet die App in Chrome im richtigen Fensterformat

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
HTML_FILE="$SCRIPT_DIR/racetracker-display-1024x757.html"

if [ ! -f "$HTML_FILE" ]; then
    echo "Fehler: $HTML_FILE nicht gefunden!"
    exit 1
fi

# Chrome im App-Modus mit fester Fenstergrösse
if [ -d "/Applications/Google Chrome.app" ]; then
    open -na "Google Chrome" --args \
        --app="file://$HTML_FILE" \
        --window-size=1024,757 \
        --window-position=100,100
elif [ -d "/Applications/Chromium.app" ]; then
    open -na "Chromium" --args \
        --app="file://$HTML_FILE" \
        --window-size=1024,757
else
    echo "Chrome nicht gefunden — öffne in Standard-Browser"
    open "$HTML_FILE"
fi
