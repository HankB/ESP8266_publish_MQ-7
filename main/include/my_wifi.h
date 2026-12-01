#ifndef MY_WIFI_H
#define MY_WIFI_H
//Stuff shared between wifi.c and other C files

void init_wifi(void);
const char* get_my_hostname(void);
size_t get_my_hostname_len(void);

#endif // MY_WIFI_H