#!/bin/sh
 
SRC="/mnt/d/Development/mahaon/mahaon_ros2/"
DEST="mes@192.168.0.0:/home/mes/ros2_ws/src/mahaon_ros2/"

# Функция синхронизации по контрольным суммам (-c) без переноса времени (нет -t)
do_sync() {
	rsync -rlvc --delete \
		--exclude='.git/' \
		--exclude='build/' \
		--exclude='*.tmp' \
		--exclude='CMakeLists.txt.user' \
		--exclude='sync.sh' \
		--exclude='sync.bat' \
		"$SRC" "$DEST"
}

get_local_state() {
    find "$SRC" \
		-not -path '*/.git/*' \
		-not -path '*/build/*' \
		-not -name '*.tmp' \
		-not -name 'CMakeLists.txt.user' \
		-not -name 'sync.sh' \
		-not -name 'sync.bat' \
		-type f -printf '%T@ %p\n' 2>/dev/null
}

echo "Первичная синхронизация..."
do_sync
LAST_STATE=$(get_local_state)

echo "Слежение за изменениями..."
while true; do
    sleep 0.5
    CURRENT_STATE=$(get_local_state)
    if [ "$CURRENT_STATE" != "$LAST_STATE" ]; then
        LAST_STATE="$CURRENT_STATE"
        do_sync
    fi
done