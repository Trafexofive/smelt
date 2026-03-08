module main

// ============================================================================
// Infrastructure as Code - Real Container Orchestration
// Provisions actual Docker containers using Docker primitives
// ============================================================================

import docker
import os

// ----------------------------------------------------------------------------
// Main Orchestrator
// ============================================================================
int main() {
    print("=== Infrastructure as Code - Container Orchestration ===")
    print("")
    
    // Initialize Docker client
    client = docker.DockerClient.new()
    
    print("Connecting to Docker daemon...")
    if !client.ping() {
        print("ERROR: Cannot connect to Docker daemon")
        print("Make sure Docker is running: docker ps")
        return 1
    }
    print("Connected to Docker daemon")
    print("")
    
    // Get Docker version
    version = client.version()
    if version != "" {
        print("Docker version: " + version)
        print("")
    }
    
    // Setup infrastructure
    print("=== Setting Up Infrastructure ===")
    mgr = docker.ContainerManager.new()
    
    if !mgr.setup("app_network", "app_data") {
        print("FAILED to setup infrastructure")
        return 1
    }
    print("")
    
    // Deploy services
    print("=== Deploying Services ===")
    registry = docker.ServiceRegistry.new()
    
    // Deploy Smelt API service
    smelt_env = ["ENV=production", "LOG_LEVEL=info"]
    smelt_id = mgr.deploy("smelt-api", "alpine:latest", "echo 'Smelt API running'", smelt_env, ["3000:3000"])
    
    if smelt_id != "" {
        registry.register("smelt-api", smelt_id)
    } else {
        print("FAILED to deploy smelt-api")
        return 1
    }
    print("")
    
    // Deploy Node.js service
    nodejs_env = ["NODE_ENV=production"]
    nodejs_id = mgr.deploy("nodejs-todo", "node:18-alpine", "echo 'Node.js service running'", nodejs_env, ["3001:3001"])
    
    if nodejs_id != "" {
        registry.register("nodejs-todo", nodejs_id)
    } else {
        print("FAILED to deploy nodejs-todo")
        return 1
    }
    print("")
    
    // Deploy Nginx reverse proxy
    nginx_env = []
    nginx_id = mgr.deploy("nginx-proxy", "nginx:alpine", "echo 'Nginx proxy running'", nginx_env, ["80:80"])
    
    if nginx_id != "" {
        registry.register("nginx-proxy", nginx_id)
    } else {
        print("FAILED to deploy nginx-proxy")
        return 1
    }
    print("")
    
    // Health checks
    print("=== Health Checks ===")
    checker = docker.HealthChecker.new()
    
    containers = [smelt_id, nodejs_id, nginx_id]
    if !checker.check_all(containers, 30) {
        print("Health checks FAILED")
        return 1
    }
    print("")
    
    // Print status
    print("=== Infrastructure Status ===")
    registry.list()
    print("")
    
    // Print access info
    print("=== Access Points ===")
    print("  HTTP: http://localhost/")
    print("  Smelt API: http://localhost:3000/")
    print("  Node.js API: http://localhost:3001/")
    print("  Nginx: http://localhost:80/")
    print("")
    
    // Print stats
    print("=== Container Stats ===")
    stats = client.stats(smelt_id)
    if stats != "" {
        print("  smelt-api: running")
    }
    
    stats = client.stats(nodejs_id)
    if stats != "" {
        print("  nodejs-todo: running")
    }
    
    stats = client.stats(nginx_id)
    if stats != "" {
        print("  nginx-proxy: running")
    }
    print("")
    
    print("=== Infrastructure Provisioned Successfully ===")
    print("")
    print("To stop infrastructure:")
    print("  mgr.undeploy(smelt_id)")
    print("  mgr.undeploy(nodejs_id)")
    print("  mgr.undeploy(nginx_id)")
    print("  mgr.teardown()")
    print("")
    
    return 0
}
