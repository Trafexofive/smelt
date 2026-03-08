module main

// ============================================================================
// Infrastructure as Code - Docker Compose Runtime
// Direct docker-compose execution from Smelt
// ============================================================================

import docker
import os

// ----------------------------------------------------------------------------
// Main
// ============================================================================
int main() {
    print("=== Docker Compose Orchestration ===")
    print("")
    print("Timestamp: " + format_int(os.timestamp()))
    print("")
    
    // Check Docker availability
    if !docker.available() {
        print("ERROR: Docker is not available")
        return 1
    }
    print("Docker is available")
    print("")
    
    // Define compose directory
    compose_dir = "./compose"
    
    // -------------------------------------------------------------------------
    // Deploy
    // -------------------------------------------------------------------------
    print("=== Deploying Stack ===")
    result = docker.deploy_compose(compose_dir)
    if result != 0 {
        print("Deployment failed!")
        return result
    }
    print("")
    
    // -------------------------------------------------------------------------
    // Show Logs
    // -------------------------------------------------------------------------
    print("=== Service Logs ===")
    
    print("--- smelt-todo logs ---")
    print(docker.compose_logs(compose_dir, "smelt-todo"))
    print("")
    
    print("--- nodejs-todo logs ---")
    print(docker.compose_logs(compose_dir, "nodejs-todo"))
    print("")
    
    print("--- nginx-proxy logs ---")
    print(docker.compose_logs(compose_dir, "nginx-proxy"))
    print("")
    
    // -------------------------------------------------------------------------
    // Summary
    // -------------------------------------------------------------------------
    print("=== Summary ===")
    print("Stack deployed using docker-compose")
    print("Directory: " + compose_dir)
    print("")
    print("To view live logs:")
    print("  docker-compose -f " + compose_dir + "/docker-compose.yml logs -f")
    print("")
    print("To stop:")
    print("  docker-compose -f " + compose_dir + "/docker-compose.yml down")
    print("")
    
    return 0
}
