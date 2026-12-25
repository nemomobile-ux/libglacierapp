#!/bin/bash
# SPDX-License-Identifier: LGPL-2.0-or-later
# A second start of a hung application must not wait for it: it shows its own window (GlacierApp::app()).
# Run it in a session bus of its own: dbus-run-session -- single-instance-hung.sh APP STEPS
APP=$1
STEPS=$2
SERVICE=org.glacier.single_instance_app

SINGLE_INSTANCE_HANG=1 "$APP" &
HUNG=$!

for i in $(seq 100); do
    if dbus-send --session --print-reply --dest=org.freedesktop.DBus / org.freedesktop.DBus.NameHasOwner \
        string:$SERVICE | grep -q true; then
        break
    fi
    sleep 0.1
done

# The D-Bus default timeout is 25 s
GLACIER_TEST_STEPS=$STEPS timeout 15 "$APP"
RESULT=$?
kill $HUNG
if [ $RESULT -ne 0 ]; then
    echo "FAIL: the second start exited with $RESULT"
    exit 1
fi
