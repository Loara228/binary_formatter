#pragma once

#include <stdint.h>

#define GREETINGS_PACKET_TAG "GreetingsPacket"
typedef struct {
    char* name;
} GreetingsPacket;

#define REDIRECT_PACKET_TAG "RedirectPacket"
typedef struct {
    char* receiver;
    char* pk;
} RedirectPacket;
