#!/bin/bash
# A second start of an application gives its arguments to the running one and exits (GlacierApp::app()).
# Run it in a session bus of its own: dbus-run-session -- single-instance.sh APP STEPS
APP=$1
STEPS=$2
SERVICE=org.glacier.single_instance_app

GLACIER_TEST_STEPS=$STEPS "$APP" &
FIRST=$!

for i in $(seq 100); do
    if dbus-send --session --print-reply --dest=org.freedesktop.DBus / org.freedesktop.DBus.NameHasOwner \
        string:$SERVICE | grep -q true; then
        break
    fi
    sleep 0.1
done

# A second prestart exits at once and leaves the running one alone
if ! timeout 10 "$APP" --prestart; then
    echo "FAIL: the second prestart did not exit with 0"
    kill $FIRST
    exit 1
fi

# The token of the launcher goes to the running app, which activates its window with it
if ! XDG_ACTIVATION_TOKEN=test-token timeout 10 "$APP" tel:+12345 --flag; then
    echo "FAIL: the second start did not exit with 0"
    kill $FIRST
    exit 1
fi

# The steps of the first start pass when it got the arguments
wait $FIRST
