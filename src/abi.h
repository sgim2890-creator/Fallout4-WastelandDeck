#pragma once
#include <cstddef>

// Minimum Win64 ABI prefixes consumed by this plugin. Runtime-provided
// objects are borrowed. Match PluginAPI.h field offsets, never construct an
// extender object or assume a shorter interface has a particular callback.
constexpr U runtime=0x010b0f00;  // Steam Fallout 4 1.11.240.0
constexpr U uid=0x314B4457;      // co-save identifier, stable since v1
struct API {
 U se, runtime, editorVersion, editor;
 void* (*query)(U);
 U (*handle)();
};
struct Message {
 const char* sender;
 U type, len;
 void* data;
};
struct Messages {
 using Receiver=void (*)(Message*);
 U version;
 bool (*listen)(U,const char*,Receiver);
};
struct Serial {
 using Callback=void (*)(const Serial*);
 using Bind=void (*)(U,Callback);
 U version;
 void (*id)(U,U);
 Bind revert, save, load;
 P reservedDelete;
 bool (*write)(U,U,const void*,U);
 P reservedStream[2];
 bool (*next)(U*,U*,U*);
 U (*read)(void*,U);
};
struct Metadata {
 U data, plugin;
 char name[256], author[256];
 U address=4, layout=0;
 U versions[16]{runtime};
 U minimum=0;
 U reservedFlags[2]{};
 unsigned char reserved[512]{};
};
static_assert(sizeof(P)==8 && offsetof(API,query)==16 && offsetof(API,handle)==24);
static_assert(offsetof(Message,data)==16 && offsetof(Messages,listen)==8);
static_assert(offsetof(Serial,write)==48 && offsetof(Serial,next)==72 && offsetof(Serial,read)==80);
static_assert(sizeof(Metadata)==1116 && offsetof(Metadata,versions)==528);
