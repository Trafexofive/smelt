module main

// ============================================================================
// Infrastructure as Code - Direct Docker Provisioning
// No YAML files - Smelt runtime executes Docker commands directly
// ============================================================================

import docker
import os
import string

// ----------------------------------------------------------------------------
// Main Orchestrator
// ============================================================================
int main() {
    print("=== Infrastructure as Code - Direct Provisioning ===")
    print("")
    print("Timestamp: " + string.format_int(os.timestamp()))
    print("Process ID: " + string.format_int(os.process_id()))
    print("")
    
    // Check Docker availability
    print("=== Checking Docker ===")
    if !docker.available() {
        print("ERROR: Docker is not available")
        print("Make sure Docker is installed and running")
        return 1
    }
    print("Docker is available")
    print("")
    
    // Show current state
    print("=== Current Containers ===")
    print(docker.ps())
    print("")
    
    print("=== Current Images ===")
    print(docker.images())
    print("")
    
    // Deploy stack
    print("=== Deploying Stack ===")
    result = docker.deploy_stack()
    if result != 0 {
        print("Deployment failed!")
        return result
    }
    print("")
    
    // Show final status
    print("=== Final Status ===")
    print(docker.ps())
    print("")
    
    // Summary
    print("=== Infrastructure Summary ===")
    print("")
    print("Services deployed:")
    print("  - smelt-todo (http://localhost:3000)")
    print("  - nodejs-todo (http://localhost:3001)")
    print("  - nginx-proxy (http://localhost:80)")
    print("")
    print("To view logs:")
    print("  docker logs smelt-todo")
    print("  docker logs nodejs-todo")
    print("  docker logs nginx-proxy")
    print("")
    print("To stop services:")
    print("  docker stop smelt-todo nodejs-todo nginx-proxy")
    print("  docker rm smelt-todo nodejs-todo nginx-proxy")
    print("")
    
    return 0
}
