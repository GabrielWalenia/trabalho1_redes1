#!/bin/bash
# Limpa tudo se já existir (para evitar erro de "File exists")
sudo ip netns del ns1 2>/dev/null
sudo ip netns del ns2 2>/dev/null

# Cria os ambientes e o cabo
sudo ip netns add ns1
sudo ip netns add ns2
sudo ip link add veth1 type veth peer name veth2

# Conecta e sobe as interfaces
sudo ip link set veth1 netns ns1
sudo ip link set veth2 netns ns2
sudo ip netns exec ns1 ip link set veth1 up
sudo ip netns exec ns1 ip link set lo up
sudo ip netns exec ns2 ip link set veth2 up
sudo ip netns exec ns2 ip link set lo up

echo "Laboratório pronto: ns1 (veth1) <---> ns2 (veth2)"