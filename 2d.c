#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <wayland-client.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

struct wl_display *display;
struct wl_registry *registry;
struct wl_compositor *compositor;
struct wl_surface *surface;
struct wl_shm *shm;
struct wl_shm_pool *shm_pool;
struct wl_buffer *buffer;

int width = 400, height = 300;
int stride;
int size;
void *data;


static void registry_handler(
    void *data, 
    struct wl_registry *registry, 
    uint32_t id, 
    const char *interface, 
    uint32_t version
)
{
    if (strcmp(interface, "wl_compositor") == 0 )
        compositor = (struct wl_compositor*)wl_registry_bind(
            registry, 
            id, 
            &wl_compositor_interface, 
            1);

    else if (strcmp(interface, "wl_shm") == 0)
        shm = (struct wl_shm*)wl_registry_bind(
            registry,
            id,
            &wl_shm_interface,
            1);
}

static void registry_remover(
    void *data, 
    struct wl_registry *registry,
    uint32_t id
) {}

static const struct wl_registry_listener registry_listener = {
    registry_handler,
    registry_remover
};

int main()
{
    display = wl_display_connect(NULL);
    if(!display)
    {
        fprintf(stderr, "Failed to connect to Wayland.\n");
        return -1;
    }

    registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &registry_listener, NULL);
    wl_display_roundtrip(display);

    if (!compositor || !shm)
    {
        fprintf(stderr, "Required globals missing.\n");
        return -1;
    }

    surface = wl_compositor_create_surface(compositor);
    if (!surface) {
        fprintf(stderr, "Failed to create surface\n");
        return -1;
    }

    stride = width * 4;
    size = stride * height;
    int fd = open("/tmp/2d_shm", O_CREAT | O_RDWR, 0666);
    ftruncate(fd, size);
    data = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    shm_pool = wl_shm_create_pool(shm, fd, size);
    buffer = wl_shm_pool_create_buffer(shm_pool, 0, width, height, stride, WL_SHM_FORMAT_XRGB8888);
    wl_surface_attach(surface, buffer, 0, 0);
    wl_surface_commit(surface);

    printf("Wayland surface created!");

    while (1)
    {
        wl_display_dispatch(display);

        
    }

    wl_surface_destroy(surface);
    wl_compositor_destroy(compositor);
    wl_display_disconnect(display);

    return 0;
}