#!/bin/bash

calculate_pitch() {
	original_frequency="$1"
	note="$2"

	if type bc > /dev/null 2>&1; then
		echo "440 * e( ($note-69) / 12 * l(2) ) / $original_frequency" | bc -l
	fi
}

mkdir -p ./assets

for f in resources/*.wav; do
	original_frequency=$(cat "$f.freq")
	dir="./assets/$(basename "$f").notes"
	mkdir -p "$dir"

	for note in `seq 0 127`; do
		echo "$note"
		pitch=$(calculate_pitch $original_frequency $note)

		ffmpeg \
			-i "$f" \
			-af "rubberband=pitch=$pitch:tempo=1.0" \
			"$dir/$note.wav" \
			-hide_banner \
			-loglevel warning \
			-y
	done
done
