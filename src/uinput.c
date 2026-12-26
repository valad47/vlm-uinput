#include <linux/uinput.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "lua.h"
#include "lualib.h"

typedef struct Device {
    int fd;
} Device;

void destructor(lua_State *L, void *ptr) {
    Device *device = ptr;
    if(device->fd < 0) return;
    ioctl(device->fd, UI_DEV_DESTROY);
    close(device->fd);
    device->fd = -1;
}

void emit(int fd, int type, int code, int val){
    struct input_event ie;

    ie.type = type;
    ie.code = code;
    ie.value = val;

    ie.time.tv_sec = 0;
    ie.time.tv_usec = 0;

    write(fd, &ie, sizeof(ie));
}

int vlm_create_device(lua_State *L) {
    int vendor = luaL_checkinteger(L, 1);
    int product = luaL_checkinteger(L, 2);
    const char* devName = luaL_checkstring(L, 3);

    Device *device = lua_newuserdatadtor(L, sizeof(Device), destructor);
    device->fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if(device->fd < 0) luaL_error(L, "Failed to open uinput\n");

    ioctl(device->fd, UI_SET_EVBIT, EV_KEY);
    for(int i = 0; i <= KEY_MAX; i++)
        ioctl(device->fd, UI_SET_KEYBIT, i);
    ioctl(device->fd, UI_SET_EVBIT, EV_BTN);
    for(int i = 0; i <= BTN_MAX; i++)
        ioctl(device->fd, UI_SET_BTNBIT, i);
    ioctl(device->fd, UI_SET_EVBIT, EV_REL);
    for(int i = 0; i <= REL_MAX; i++)
        ioctl(device->fd, UI_SET_RELBIT, i);


    struct uinput_setup usetup;
    memset(&usetup, 0, sizeof(usetup));
    usetup.id.bustype = BUS_USB;
    usetup.id.vendor = vendor;
    usetup.id.product = product;
    strcpy(usetup.name, devName);

    ioctl(device->fd, UI_DEV_SETUP, &usetup);
    ioctl(device->fd, UI_DEV_CREATE);

    return 1;
}

int vlm_send_key(lua_State *L) {
    Device *device = lua_touserdata(L, 1);
    if(!device) luaL_error(L, "No device provided\n");
    if(device->fd < 0) luaL_error(L, "Attempt to using destroyed device\n");
    int key = luaL_checkinteger(L, 2);
    int type = luaL_checkinteger(L, 3);
    int state = luaL_checkinteger(L, 4);

    emit(device->fd, type, key, state);
    emit(device->fd, EV_SYN, SYN_REPORT, 0);

    return 0;
}

int vlm_destroy_device(lua_State *L) {
    Device *device = lua_touserdata(L, 1);
    if(!device) return 0;
    destructor(L, device);
}
