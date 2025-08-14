#ifndef CONNECTION_H
#define CONNECTION_H

#include <WiFi.h>

class Connection
{

public:
    IPAddress local_IP;
    IPAddress gateway;
    String ssid;
    String password;
    Connection(String ssid, String password, IPAddress local_IP, IPAddress gateway) : ssid(ssid), password(password), local_IP(local_IP), gateway(gateway) {}
};

#endif