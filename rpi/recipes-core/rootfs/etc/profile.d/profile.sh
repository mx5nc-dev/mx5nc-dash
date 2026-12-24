IP_LIST="192.168.1.104/24 192.168.7.77/24"
GW="192.168.7.254"

if [ ! -e /tmp/.profile_applied ]; then
    echo "Configuring..."

    for IP in ${IP_LIST}
    do
        sudo ip addr add $IP dev eth0
    done
    sudo ip link set dev eth0 up
    
    sudo ip route add default via ${GW}


    sudo ip link set dev can0 type can bitrate 500000
    sudo ip link set dev can0 txqueuelen 1000
    sudo ip link set dev can0 up


    touch /tmp/.profile_applied


else
    echo "Already configured"
fi

echo "IP: ${IP_LIST}"
sync
if [ -e /data/lv_port_linux/build/bin/main ]; then
    sudo /data/lv_port_linux/build/bin/main
fi

