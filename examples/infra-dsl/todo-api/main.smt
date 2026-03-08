module main

// ============================================================================
// Smelt Todo API - Real Microservice
// Health endpoint + basic HTTP server
// ============================================================================

import http
import string

// ----------------------------------------------------------------------------
// Main HTTP Server
// ----------------------------------------------------------------------------
int main() {
    port = 3000
    
    print("=== Smelt Todo API ===")
    print("Starting server on port " + string.format_int(port))
    print("Endpoints:")
    print("  GET  /health - Health check")
    print("  GET  /todos  - List todos")
    print("  POST /todos  - Create todo")
    print("")
    
    // Start HTTP server
    server_fd = http.listen(port, 16)
    
    if server_fd < 0 {
        print("FAILED to start server")
        return 1
    }
    
    print("Server running...")
    print("")
    
    // Main loop
    while true {
        client_fd = http.accept(server_fd)
        
        if client_fd < 0 {
            continue
        }
        
        // Send health response
        body = "{\"status\":\"healthy\",\"service\":\"smelt-todo\",\"version\":\"1.0.0\"}"
        http.write_text(client_fd, 200, "OK", body)
        http.close(client_fd)
    }
    
    return 0
}
