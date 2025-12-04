#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <gui/view.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/submenu.h>
#include <gui/modules/text_box.h>
#include <gui/modules/widget.h>
#include <storage/storage.h>
#include <notification/notification_messages.h>

#include "flipper_http.h"

#define TAG "GopherApp"

// Scene IDs
typedef enum {
    GopherSceneBookmarks,
    GopherSceneMenu,
    GopherSceneText,
    GopherSceneCount,
} GopherScene;

// View IDs
typedef enum {
    GopherViewSubmenu,
    GopherViewTextBox,
    GopherViewWidget,
} GopherView;

// App state
typedef struct {
    ViewDispatcher* view_dispatcher;
    Submenu* submenu;
    TextBox* text_box;
    Widget* widget;
    FlipperHTTP* fhttp;
    
    FuriString* current_host;
    uint16_t current_port;
    FuriString* current_selector;
    FuriString* response_buffer;
    
    bool is_connected;
    GopherScene current_scene;
} GopherApp;

// Default bookmarks from https://darrengoossens.wordpress.com/2020/03/27/my-top-gopher-sites/
typedef struct {
    const char* name;
    const char* host;
    uint16_t port;
    const char* selector;
} GopherBookmark;

static const GopherBookmark default_bookmarks[] = {
    {"Floodgap Systems", "gopher.floodgap.com", 70, "/"},
    {"Veronica-2 Search", "gopher.floodgap.com", 70, "/v2/vs"},
    {"txtn.ws News", "txtn.ws", 70, "/"},
    {"Gopherpedia", "gopherpedia.com", 70, "/"},
    {"Project Gutenberg", "gopher.ibiblio.org", 70, "/pub/docs/books/gutenberg"},
    {"CTAN (TeX Archive)", "ctan.org", 70, "/"},
    {"Telefisk", "telefisk.org", 70, "/"},
    {"Quix.us", "quix.us", 70, "/"},
    {"CNN via Codevoid", "codevoid.de", 70, "/cgi-bin/gopherfeed.cgi?feed=cnn"},
    {"Cocktails Home", "cocktails.home.cx", 70, "/"},
    {"Weather (AU)", "rainmaker.wunderground.com", 70, "/"},
    {"SDF.org", "sdf.org", 70, "/"},
    {"Bitreich", "bitreich.org", 70, "/"},
    {"Gopher Lawn News", "gopher.zcrayfish.soy", 70, "/news/"},
    {"The Gopher Project", "gopher.quux.org", 70, "/"},
};

#define BOOKMARK_COUNT (sizeof(default_bookmarks) / sizeof(default_bookmarks[0]))

// Forward declarations
static void gopher_app_show_bookmarks(GopherApp* app);
static void gopher_app_fetch_gopher(GopherApp* app, const char* host, uint16_t port, const char* selector);

// Callback for submenu selection
static void gopher_submenu_callback(void* context, uint32_t index) {
    GopherApp* app = context;
    
    if(index < BOOKMARK_COUNT) {
        const GopherBookmark* bookmark = &default_bookmarks[index];
        FURI_LOG_I(TAG, "Selected: %s", bookmark->name);
        
        furi_string_set(app->current_host, bookmark->host);
        app->current_port = bookmark->port;
        furi_string_set(app->current_selector, bookmark->selector);
        
        gopher_app_fetch_gopher(app, bookmark->host, bookmark->port, bookmark->selector);
    }
}

// Show bookmarks menu
static void gopher_app_show_bookmarks(GopherApp* app) {
    submenu_reset(app->submenu);
    submenu_set_header(app->submenu, "Gopher Bookmarks");
    
    for(size_t i = 0; i < BOOKMARK_COUNT; i++) {
        submenu_add_item(
            app->submenu,
            default_bookmarks[i].name,
            i,
            gopher_submenu_callback,
            app
        );
    }
    
    view_dispatcher_switch_to_view(app->view_dispatcher, GopherViewSubmenu);
}

// Fetch Gopher content
static void gopher_app_fetch_gopher(GopherApp* app, const char* host, uint16_t port, const char* selector) {
    FURI_LOG_I(TAG, "fetch_gopher called: %s:%u%s", host, port, selector);
    
    if(!app->fhttp) {
        FURI_LOG_E(TAG, "FlipperHTTP not initialized");
        return;
    }
    
    FURI_LOG_I(TAG, "fhttp OK, showing widget");
    
    // Show loading widget
    widget_reset(app->widget);
    widget_add_string_element(app->widget, 64, 20, AlignCenter, AlignCenter, FontPrimary, "Connecting...");
    widget_add_string_element(app->widget, 64, 32, AlignCenter, AlignCenter, FontSecondary, host);
    view_dispatcher_switch_to_view(app->view_dispatcher, GopherViewWidget);
    
    // Setup for file-based data collection
    app->fhttp->save_received_data = true;
    app->fhttp->method = GET; // Set method to GET so RX callback handles data correctly
    snprintf(app->fhttp->file_path, sizeof(app->fhttp->file_path), "/ext/apps_data/gopher_browser/gopher_temp.txt");
    
    Storage* storage = furi_record_open(RECORD_STORAGE);
    storage_common_remove(storage, app->fhttp->file_path);
    furi_record_close(RECORD_STORAGE);
    
    FURI_LOG_I(TAG, "About to send GOPHER command");
    
    // Send GOPHER command - ESP32 will respond with [GET/SUCCESS] then stream data then [GET/END]
    FuriString* gopher_command = furi_string_alloc();
    furi_string_printf(gopher_command, "[GOPHER:%s:%u:%s]", host, port, selector);
    
    FURI_LOG_I(TAG, "Command: %s", furi_string_get_cstr(gopher_command));
    
    app->fhttp->started_receiving = false;
    
    FURI_LOG_I(TAG, "Calling flipper_http_send_data...");
    if(!flipper_http_send_data(app->fhttp, furi_string_get_cstr(gopher_command))) {
        FURI_LOG_E(TAG, "Failed to send GOPHER command");
        widget_reset(app->widget);
        widget_add_string_element(app->widget, 64, 32, AlignCenter, AlignCenter, FontPrimary, "Send failed");
        furi_string_free(gopher_command);
        app->fhttp->save_received_data = false;
        return;
    }
    FURI_LOG_I(TAG, "Command sent, state=%d", app->fhttp->state);
    furi_string_free(gopher_command);
    
    // Wait for ESP32 to send [GET/SUCCESS] and start receiving
    FURI_LOG_I(TAG, "Waiting for [GET/SUCCESS]...");
    uint32_t start_timeout = 50; // 5 seconds to start
    while(!app->fhttp->started_receiving && start_timeout > 0) {
        if(start_timeout % 10 == 0) {
            FURI_LOG_I(TAG, "Still waiting, started_receiving=%d, state=%d, timeout=%lu", 
                       app->fhttp->started_receiving, app->fhttp->state, (unsigned long)start_timeout);
            if(app->fhttp->last_response && strlen(app->fhttp->last_response) > 0) {
                FURI_LOG_I(TAG, "last_response: %s", app->fhttp->last_response);
            }
        }
        furi_delay_ms(100);
        start_timeout--;
    }
    
    if(!app->fhttp->started_receiving) {
        FURI_LOG_E(TAG, "Timeout waiting for [GET/SUCCESS]. Final state: started_receiving=%d, state=%d", 
                   app->fhttp->started_receiving, app->fhttp->state);
        if(app->fhttp->last_response && strlen(app->fhttp->last_response) > 0) {
            FURI_LOG_E(TAG, "Final last_response: %s", app->fhttp->last_response);
        }
        
        widget_reset(app->widget);
        widget_add_string_element(app->widget, 64, 20, AlignCenter, AlignCenter, FontPrimary, "No [GET/SUCCESS]");
        
        char debug[64];
        snprintf(debug, sizeof(debug), "method=%d save=%d", app->fhttp->method, app->fhttp->save_received_data);
        widget_add_string_element(app->widget, 64, 32, AlignCenter, AlignCenter, FontSecondary, debug);
        
        if(app->fhttp->last_response && strlen(app->fhttp->last_response) > 0) {
            widget_add_string_element(app->widget, 64, 44, AlignCenter, AlignCenter, FontSecondary, app->fhttp->last_response);
        }
        
        app->fhttp->save_received_data = false;
        return;
    }
    
    FURI_LOG_I(TAG, "Got [GET/SUCCESS], now waiting for data...");
    
    // Now wait for data to complete (started_receiving becomes false when [GET/END] is received)
    uint32_t timeout = 100; // 10 seconds for full transfer
    while(app->fhttp->started_receiving && timeout > 0) {
        furi_delay_ms(100);
        timeout--;
    }
    
    app->fhttp->save_received_data = false;
    
    if(timeout == 0) {
        widget_reset(app->widget);
        widget_add_string_element(app->widget, 64, 32, AlignCenter, AlignCenter, FontPrimary, "Timeout");
        return;
    }
    
    // Load data from file
    storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    
    if(!storage_file_open(file, app->fhttp->file_path, FSAM_READ, FSOM_OPEN_EXISTING)) {
        widget_reset(app->widget);
        widget_add_string_element(app->widget, 64, 32, AlignCenter, AlignCenter, FontPrimary, "No data received");
        storage_file_free(file);
        furi_record_close(RECORD_STORAGE);
        return;
    }
    
    // Read file into buffer
    furi_string_reset(app->response_buffer);
    char buffer[256];
    while(true) {
        uint16_t bytes_read = storage_file_read(file, buffer, sizeof(buffer) - 1);
        if(bytes_read == 0) break;
        buffer[bytes_read] = '\0';
        furi_string_cat(app->response_buffer, buffer);
    }
    
    storage_file_close(file);
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
    
    // Display the content
    if(furi_string_size(app->response_buffer) > 0) {
        text_box_reset(app->text_box);
        text_box_set_text(app->text_box, furi_string_get_cstr(app->response_buffer));
        text_box_set_font(app->text_box, TextBoxFontText);
        view_dispatcher_switch_to_view(app->view_dispatcher, GopherViewTextBox);
    } else {
        widget_reset(app->widget);
        widget_add_string_element(app->widget, 64, 32, AlignCenter, AlignCenter, FontPrimary, "Empty response");
    }
}

// View dispatcher callbacks
static bool gopher_back_event_callback(void* context) {
    GopherApp* app = context;
    
    if(app->current_scene == GopherSceneBookmarks) {
        // Exit app
        view_dispatcher_stop(app->view_dispatcher);
        return true;
    } else {
        // Go back to bookmarks
        gopher_app_show_bookmarks(app);
        return true;
    }
}

// Allocate app
static GopherApp* gopher_app_alloc() {
    GopherApp* app = malloc(sizeof(GopherApp));
    
    // Allocate strings
    app->current_host = furi_string_alloc();
    app->current_selector = furi_string_alloc();
    app->response_buffer = furi_string_alloc();
    
    // Initialize FlipperHTTP
    app->fhttp = flipper_http_alloc();
    if(!app->fhttp) {
        FURI_LOG_E(TAG, "Failed to allocate FlipperHTTP");
    }
    
    // Create view dispatcher
    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_navigation_event_callback(app->view_dispatcher, gopher_back_event_callback);
    
    // Create views
    app->submenu = submenu_alloc();
    view_dispatcher_add_view(app->view_dispatcher, GopherViewSubmenu, submenu_get_view(app->submenu));
    
    app->text_box = text_box_alloc();
    view_dispatcher_add_view(app->view_dispatcher, GopherViewTextBox, text_box_get_view(app->text_box));
    
    app->widget = widget_alloc();
    view_dispatcher_add_view(app->view_dispatcher, GopherViewWidget, widget_get_view(app->widget));
    
    app->is_connected = false;
    app->current_scene = GopherSceneBookmarks;
    
    return app;
}

// Free app
static void gopher_app_free(GopherApp* app) {
    // Remove views
    view_dispatcher_remove_view(app->view_dispatcher, GopherViewSubmenu);
    view_dispatcher_remove_view(app->view_dispatcher, GopherViewTextBox);
    view_dispatcher_remove_view(app->view_dispatcher, GopherViewWidget);
    
    // Free views
    submenu_free(app->submenu);
    text_box_free(app->text_box);
    widget_free(app->widget);
    
    // Free view dispatcher
    view_dispatcher_free(app->view_dispatcher);
    
    // Free FlipperHTTP
    if(app->fhttp) {
        flipper_http_free(app->fhttp);
    }
    
    // Free strings
    furi_string_free(app->current_host);
    furi_string_free(app->current_selector);
    furi_string_free(app->response_buffer);
    
    free(app);
}

// App entry point
int32_t gopher_app(void* p) {
    UNUSED(p);
    
    GopherApp* app = gopher_app_alloc();
    
    // Attach view dispatcher to GUI
    Gui* gui = furi_record_open(RECORD_GUI);
    view_dispatcher_attach_to_gui(app->view_dispatcher, gui, ViewDispatcherTypeFullscreen);
    
    // Check WiFi board connection with PING
    FURI_LOG_I(TAG, "Testing WiFi board connection...");
    if(app->fhttp) {
        if(flipper_http_send_command(app->fhttp, HTTP_CMD_PING)) {
            // Wait for PONG
            uint8_t counter = 20;
            while(app->fhttp->state == INACTIVE && counter > 0) {
                furi_delay_ms(100);
                counter--;
            }
            
            if(counter > 0) {
                FURI_LOG_I(TAG, "WiFi board connected!");
                app->is_connected = true;
            } else {
                FURI_LOG_W(TAG, "No response from WiFi board");
            }
        }
    }
    
    // Show bookmarks
    gopher_app_show_bookmarks(app);
    
    // Run view dispatcher
    view_dispatcher_run(app->view_dispatcher);
    
    // Cleanup
    furi_record_close(RECORD_GUI);
    
    gopher_app_free(app);
    
    return 0;
}
