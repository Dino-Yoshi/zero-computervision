#include <wayland-client.h>
#include <stdio.h>

// pulled from wayland-book docs
int main(int argc, char *argv[]){
    // helper function from way-land cli
    struct wl_display *display = wl_display_connect(NULL);

    // no monitor
    if(!display) {
        fprintf(stderr, "Failed to connect to Wayland display.\n");
        return 1;
    }

    // yes monitor
    fprintf(stderr, "Connection established!\n");

    // display the monitor and exit.
    wl_display_disconnect(display);
    return 0;

}

