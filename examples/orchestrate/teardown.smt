module main

// ============================================================================
// Infrastructure Teardown - Stop and Remove All Services
// ============================================================================

import docker
import os

// ----------------------------------------------------------------------------
// Main
// ============================================================================
int main() {
    print("=== Infrastructure Teardown ===")
    print("")
    print("Timestamp: " + format_int(os.timestamp()))
    print("")
    
    // Check Docker availability
    if !docker.available() {
        print("ERROR: Docker is not available")
        return 1
    }
    
    // Show current state
    print("=== Current Containers ===")
    print(docker.ps())
    print("")
    
    // Stop services
    print("=== Stopping Services ===")
    
    print("Stopping smelt-todo...")
    docker.stop("smelt-todo")
    
    print("Stopping nodejs-todo...")
    docker.stop("nodejs-todo")
    
    print("Stopping nginx-proxy...")
    docker.stop("nginx-proxy")
    
    print("")
    
    // Remove containers
    print("=== Removing Containers ===")
    
    print("Removing smelt-todo...")
    docker.rm("smelt-todo")
    
    print("Removing nodejs-todo...")
    docker.rm("nodejs-todo")
    
    print("Removing nginx-proxy...")
    docker.rm("nginx-proxy")
    
    print("")
    
    // Remove images
    print("=== Removing Images ===")
    
    print("Removing smelt-todo:latest...")
    docker.rmi("smelt-todo:latest")
    
    print("Removing node:18-alpine...")
    docker.rmi("node:18-alpine")
    
    print("Removing nginx:alpine...")
    docker.rmi("nginx:alpine")
    
    print("")
    
    // Show final state
    print("=== Final State ===")
    print(docker.ps())
    print("")
    print(docker.images())
    print("")
    
    print("Teardown complete!")
    
    return 0
}
