#include <wayland-client.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// globals
static struct wl_output *monitors[2];
static int monitorCount = 0;


// remove registry
static void registry_handle_global_remove(void *data, struct wl_registry *registry, uint32_t name){
    // blank
}
// add registry
static void registry_handle_global(void *data, struct wl_registry *registry, uint32_t name, const char *interface, uint32_t version){
    
    char *wantedStr = "wl_output"; // what specific interface do we want, the monitors.
    struct wl_output *monitorBind = NULL; // pointer of type struct wl_output
    //
    if (strcmp(interface, wantedStr) == 0) {
        printf("interface: '%s', version: %d, name: %d\n", interface, version, name);



        // is the array empty
        if (sizeof(monitors)/sizeof(monitors[0]) > monitorCount){

            monitorBind = wl_registry_bind(registry, name, &wl_output_interface, version); // get the monitor
            monitors[monitorCount] = monitorBind; // add item
            monitorCount++; // increment our index counter
        }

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

    // print our monitors
    for(int i = 0; i < monitorCount; i++){
        printf("monitor: '%p'\n", (void*)monitors[i]);
        wl_output_release(monitors[i]); 
    }



    // display the monitor and exit.
    wl_display_disconnect(display);

    return 0;

}

