#!/bin/sh

case "$1" in
    start)
        # Shairport-sync is starting playback
        /etc/init.d/S21organ stop
        ;;
    stop)
        /etc/init.d/S21organ start
        ;;
esac
