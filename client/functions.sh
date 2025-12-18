# these functions expects the following shell variable to be set:

# EEM=<url to the CircuitSetup meter>


function get-status () {
    curl --silent "${EEM}/get-status" | jq
}

function firmware-pio-update() {
    pio run -t upload --upload-port /dev/tty.u*
}

function firmware-update() {
    curl -H "Content-type: application/octet-stream" \
         --data-binary @.pio/build/eem-nodemcu32s/firmware.bin \
         "${EEM}/firmware/update"
}

function wifi-set-config () {
    curl --silent "${EEM}/wifi/set-config?ssid=$1&pass=$2"
}

function meter-get-last-values () {
    curl --silent "${EEM}/meter/get-last-values" | jq
}

function meter-clear-energy-accumulators () {
    curl --silent "${EEM}/meter/clear-energy-accumulators?circuits=${1:-a}"
}


function meter-get-calibration () {
    curl --silent "${EEM}/meter/get-calibration?circuit=$1" | jq
}

function meter-calibrate-ioffset () {
    curl --silent "${EEM}/meter/calibrate?what=ioffset&circuit=$1" | jq
}

function meter-calibrate-ugain () {
    curl --silent "${EEM}/meter/calibrate?what=ugain&circuit=$1&actual=$2" | jq
}

function meter-calibrate-igain () {
    curl --silent "${EEM}/meter/calibrate?what=igain&circuit=$1&actual=$2" | jq
}

function meter-calibrate-pqoffset () {
    curl --silent "${EEM}/meter/calibrate?what=pqoffset&circuit=$1" | jq
}

function meter-calibrate-pqgain () {
    curl --silent "${EEM}/meter/calibrate?what=pqgain&circuit=$1&actual=$2" | jq
}

function meter-calibrate-phi () {
    curl --silent "${EEM}/meter/calibrate?circuit=$1&actual=$2" | jq
}

function meter-save-calibration () {
    curl --silent "${EEM}/meter/save-calibration?circuit=$1"
}

function get-register () {
    # a = atm chip, 0 based
    # r = register, probably '0x..'
    curl --silent "${EEM}/meter/get-register?a=$1&r=$2"
}

function set-register () {
    # a = atm chip, 0 based
    # r = register, probably '0x..'
    # v = value, '0x<hex>' or '<decimal>'
    curl --silent "${EEM}/meter/set-register?a=$1&r=$2&v=$3"
}


function datastore-get-config () {
    curl --silent "${EEM}/datastore/get-config" | jq
}

# formats:
# 1 AaRr,AaRr,,AaRr
# 2 AaRr,AaRr,,AaRr,AaRr
# 3 ,,,UAaRr,AaRr,AaRr,,,,UAaRr,AaRr,AaRr

function datastore-set-config () {
    curl --silent "${EEM}/datastore/set-config?format=3&values_to_store=,,,UAaRr,AaRr,AaRr,,,,UAaRr,AaRr,AaRr&interval=300"
}

function datastore-clear () {
    curl --silent "${EEM}/datastore/clear"
}

function upload-get-config () {
    curl --silent "${EEM}/upload/get-config" | jq
}

function upload-set-config () {
    curl --silent "${EEM}/upload/set-config?base_url=$1&interval=${2:-3600}"
}

function upload-upload () {
    # defaults: upload all
    curl --silent "${EEM}/upload/upload?start=${1:-0}&end=${2:1900000000}"
}
