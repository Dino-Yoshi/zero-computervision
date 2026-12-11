#include <wayland-client.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// remove registry
static void registry_handle_global_remove(void *data, struct wl_registry *registry, uint32_t name){
    // blank
}
// add registry
static void registry_handle_global(void *data, struct wl_registry *registry, uint32_t name, const char *interface, uint32_t version){
    
    char *wantedStr = "wl_output";
    struct wl_output *monitorBind = NULL;

    if (strcmp(interface, wantedStr) == 0) {
        printf("interface: '%s', version: %d, name: %d\n", interface, version, name);

        monitorBind = wl_registry_bind(registry, name, &wl_output_interface, version); // get the monitor

        printf("monitor: '%p'", monitorBind); // print the monitor
    }
}
// registry stuff
static const struct wl_registry_listener registry_listener = {
    .global = registry_handle_global,
    .global_remove = registry_handle_global_remove,
};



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

    
    // now we actually get the registry
    struct wl_registry *registry = wl_display_get_registry(display); 
    wl_registry_add_listener(registry, &registry_listener, NULL);
    wl_display_roundtrip(display);



    // display the monitor and exit.
    wl_display_disconnect(display);

    return 0;

}

