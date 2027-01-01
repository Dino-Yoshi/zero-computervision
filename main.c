define _GNU_SOURCE
#include <wayland-client.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "protocols/ext-image-capture-source.h"
#include "protocols/ext-image-copy-capture.h"
#include <sys/mman.h>
#include <unistd.h>


// globals
static struct wl_output *monitors[2];
static struct wl_output *selectedMonitor = NULL;
static int monitorCount = 0;
static uint32_t bufferWidth = 0;
static uint32_t bufferHeight = 0;
static int formatSupported = 0;
static int bufferReady = 0;
static struct wl_shm *shm = NULL;


// monitor to capture
static struct ext_output_image_capture_source_manager_v1 *sourceManager = NULL;
// screen capture session
static struct ext_image_copy_capture_manager_v1 *captureManager = NULL;

// capture Sourcee
static struct ext_image_capture_source_v1 *captureSource = NULL;

// capture the session
static struct ext_image_copy_capture_session_v1 *captureSession = NULL;


// remove registry
static void registry_handle_global_remove(void *data, struct wl_registry *registry, uint32_t name){
}
// add registry
static void registry_handle_global(void *data, struct wl_registry *registry, uint32_t name, const char *interface, uint32_t version){
    
    char *wantedStr = "wl_output"; // what specific interface do we want, the monitors.
    struct wl_output *monitorBind = NULL; // pointer of type struct wl_output
    //
    if (strcmp(interface, wantedStr) == 0) {
        printf("\ninterface: '%s', version: %d, name: %d\n", interface, version, name);



        // is the array empty
        if (sizeof(monitors)/sizeof(monitors[0]) > monitorCount){

            monitorBind = wl_registry_bind(registry, name, &wl_output_interface, version); // get the monitor
            monitors[monitorCount] = monitorBind; // add item
            monitorCount++; // increment our index counter
        }
        

    }

    // handle sourceMan
    
    if (strcmp(interface, "ext_output_image_capture_source_manager_v1") == 0){
        sourceManager = wl_registry_bind(registry, name,
                                         &ext_output_image_capture_source_manager_v1_interface,
                                         1);
    }

    

    // handle captureMan
    if (strcmp(interface, "ext_image_copy_capture_manager_v1") == 0){
        captureManager = wl_registry_bind(registry, name,
                                          &ext_image_copy_capture_manager_v1_interface,
                                          1);
    }

    // does this have access to wayland shared mem
    if (strcmp(interface, "wl_shm") == 0) {
        shm = wl_registry_bind(registry, name,
                        &wl_shm_interface, 1);
    }

}
// registry stuff
static const struct wl_registry_listener registry_listener = {
    .global = registry_handle_global,
    .global_remove = registry_handle_global_remove,
};

// handling the display name
static void output_handle_name(void *data, struct wl_output *output, const char *name){
    printf("monitor:%s\n", name);

    if (strcmp(name, "DP-1") == 0){ // looking for the monitor to use for our agent.
        selectedMonitor = output;
    }
}

// handling the geometry
static void output_handle_geometry(void *data, struct wl_output *output, int32_t x,
                                   int32_t y,
                                   int32_t physical_width,
                                   int32_t physical_height,
                                   int32_t subpixel,
                                   const char *make,
                                   const char *model,
                                   int32_t transform){
    printf("\nwidth: %d", physical_width);
    printf("\nheight: %d", physical_height);
}

// handling the mode
static void output_handle_mode(void *data, struct wl_output *output,
                               uint32_t flags,
                               int32_t width,
                               int32_t height,
                               int32_t refresh){
    // blank intentionally for now
}

// handling the 'done'
static void output_handle_done(void * data, struct wl_output *wl_output){
    // blank
}

// handling the scale
static void output_handle_scale(void *data, struct wl_output *wl_output,
                                int32_t factor){
    printf("\nfactor: %d", factor);
}

// handling the desc
static void output_handle_description(void *data, struct wl_output *wl_output,
                                const char *description){
    printf("\ndesc: %s", description);
}

// monitor listener
static const struct wl_output_listener output_listener = {
    .geometry = output_handle_geometry,
    .mode = output_handle_mode,
    .done = output_handle_done,
    .scale = output_handle_scale,
    .name = output_handle_name,
    .description = output_handle_description
};

//
// getting info from windows
static void session_handle_buffer_size(
    void *data,
    struct ext_image_copy_capture_session_v1 *session,
    uint32_t width,
    uint32_t height
){
    printf("\nBuffer width: %u", width);
    printf("\nBuffer height: %u", height);
    bufferWidth = width;
    bufferHeight = height; 
}
// format for memory buffers
static void session_handle_shm_format(void *data,
                                    struct ext_image_copy_capture_session_v1 *ext_image_copy_capture_session_v1,
                                    uint32_t format){
    printf("\nFormat: %u", format);
    if (format == WL_SHM_FORMAT_XRGB8888) {
        formatSupported = 1;
    }
}

// handle device buffers
static void session_handle_dmabuf_device(void *data,
			      struct ext_image_copy_capture_session_v1 *ext_image_copy_capture_session_v1,
			      struct wl_array *device){
   // pass 
}

// format used for device buffersj
void session_handle_dmabuf_format(void *data,
			      struct ext_image_copy_capture_session_v1 *ext_image_copy_capture_session_v1,
			      uint32_t format,
			      struct wl_array *modifiers){
    // pass
}

// all constraints sent
void session_handle_done(void *data,
		     struct ext_image_copy_capture_session_v1 *ext_image_copy_capture_session_v1){
    printf("\nBuffer reqs recieved.");
    bufferReady = 1;
}


void session_handle_stopped(void *data,
			struct ext_image_copy_capture_session_v1 *ext_image_copy_capture_session_v1){
    printf("\nCapture session stopped.");
    bufferReady = 0;
}

// info from monitors struct

static const struct ext_image_copy_capture_session_v1_listener session_listener = {
    .buffer_size = session_handle_buffer_size,
    .shm_format = session_handle_shm_format,
    .dmabuf_device = session_handle_dmabuf_device,
    .dmabuf_format = session_handle_dmabuf_format,
    .done = session_handle_done,
    .stopped = session_handle_stopped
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
    
    // detect if the managers for each were found.
    if(sourceManager != NULL){
        printf("SourceManager: Bound.\n");
    }

    if(captureManager != NULL){
        printf("CaptureManager: Bound.\n");
    }

    // assign our monitors to use them for something after this loop executes
    for(int i = 0; i < monitorCount; i++){
        wl_output_add_listener(monitors[i], &output_listener, NULL);
    }
    
    // confirm the monitor selection is DP-1
    wl_display_roundtrip(display); 
    if(selectedMonitor != NULL){
        printf("Selected monitor: DP-1\n");
    }

    // create the source cap, if sourceMan and selMon are non null
    if(selectedMonitor != NULL && sourceManager != NULL){
        captureSource = ext_output_image_capture_source_manager_v1_create_source(
        sourceManager,
        selectedMonitor);
    }

    wl_display_roundtrip(display);

    // print if non null to see what it was
    if(captureSource != NULL){
        printf("\nCaptured Source: %p", captureSource);
        printf("\nCapture Source Created.");
    }

    // init capture Sesh, attempt to
    if(captureSource != NULL && captureManager != NULL){
        captureSession = ext_image_copy_capture_manager_v1_create_session(
            captureManager,
            captureSource,
            0);

    }

    // determine if detected
    if(captureSession != NULL){
        printf("\nCaptured Session: %p", captureSession);
        printf("\nCapture Session Created.");
        ext_image_copy_capture_session_v1_add_listener(captureSession, &session_listener, NULL); 
    }
    
    // ensure no communication issue regarding displays has occurred from any of the above ops
    if(wl_display_roundtrip(display) == -1){
        printf("\nComms Err.");
    }

    // test prereqs
    //
    if(shm != NULL && bufferReady && formatSupported && bufferWidth > 0 && bufferHeight > 0){
        uint64_t bytesPerPixel = 4;
        uint64_t stride = bufferWidth * bytesPerPixel;
        uint64_t bufferSize;
        if(stride <= INT32_MAX){
            bufferSize = stride * bufferHeight;
            if(bufferSize <= INT32_MAX){
                printf("\nstride: %lu", stride);
                printf("\nbufferSize: %lu", bufferSize);

                // map the pixels to specific memory addresses 
                int fd = memfd_create("zero-vision", MFD_CLOEXEC);

                // verify fd loaded properly
                if(fd != -1){

                    // verify ftruncate loaded properly
                    if(ftruncate(fd, bufferSize) == 0){

                        // find start and map pixels to mem
                        void * pixels = mmap(NULL, bufferSize,
                                             PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
                        if(pixels == MAP_FAILED){
                            perror("\nmmap failed");
                        } else{
                            printf("\npixels: %p", pixels);
                            munmap(pixels,bufferSize);
                        }

                    }
                    close(fd);
                }

        }

        
        }
        else{
            printf("\nstride or bufferSize exceeded 32b limit");
        }
    }



    
    // release our monitors when we're done with them.
    for(int i = 0; i < monitorCount; i++){
        wl_output_release(monitors[i]); 
    }
    
    // release the hold on the capture/source.
    // destroy/clean up
    if(sourceManager != NULL){

        ext_output_image_capture_source_manager_v1_destroy(sourceManager);
    }
    if(captureManager != NULL){
        ext_image_copy_capture_manager_v1_destroy(captureManager);
    }
    if(captureSession != NULL){
        ext_image_copy_capture_session_v1_destroy(captureSession);
    }
    if(captureSource != NULL){
        ext_image_capture_source_v1_destroy(captureSource);
    }
   
    // destroy shared memory holds
    if (shm != NULL) {
        wl_shm_destroy(shm);
    }


    // display the monitor and exit.
    wl_display_disconnect(display);

    return 0;

}

