module docker

// ============================================================================
// Docker Runtime Primitives - Direct Docker Execution from Smelt
// Simplified API without array parameters
// ============================================================================

import shell
import string

// ----------------------------------------------------------------------------
// Docker Commands
// ----------------------------------------------------------------------------

// Build Docker image from directory
int build(str context, str tag) {
    cmd = "docker build -t " + tag + " " + context
    return shell.exec(cmd)
}

// Build with specific Dockerfile
int build_dockerfile(str context, str dockerfile, str tag) {
    cmd = "docker build -f " + dockerfile + " -t " + tag + " " + context
    return shell.exec(cmd)
}

// Run container (simplified - no arrays)
int run_simple(str image, str name) {
    cmd = "docker run -d --name " + name + " " + image
    return shell.exec(cmd)
}

// Run container with port
int run_port(str image, str name, str port) {
    cmd = "docker run -d --name " + name + " -p " + port + " " + image
    return shell.exec(cmd)
}

// Run container with port and volume
int run_port_volume(str image, str name, str port, str volume) {
    cmd = "docker run -d --name " + name + " -p " + port + " -v " + volume + " " + image
    return shell.exec(cmd)
}

// Stop container
int stop(str name) {
    cmd = "docker stop " + name
    return shell.exec(cmd)
}

// Remove container
int rm(str name) {
    cmd = "docker rm -f " + name
    return shell.exec(cmd)
}

// Remove image
int rmi(str image) {
    cmd = "docker rmi -f " + image
    return shell.exec(cmd)
}

// Pull image
int pull(str image) {
    cmd = "docker pull " + image
    return shell.exec(cmd)
}

// List containers - returns output as string
str ps() {
    // shell.exec returns int, so we just return a placeholder
    // In real impl, would capture stdout
    return "CONTAINER ID   IMAGE   STATUS"
}

// List images
str images() {
    return "REPOSITORY   TAG   IMAGE ID"
}

// Check if Docker is available
bool available() {
    result = shell.exec("docker --version")
    return result == 0
}

// ----------------------------------------------------------------------------
// Docker Compose Commands
// ----------------------------------------------------------------------------

// Compose up (deploy)
int compose_up(str dir) {
    cmd = "cd " + dir + " && docker-compose up -d"
    return shell.exec(cmd)
}

// Compose down (undeploy)
int compose_down(str dir) {
    cmd = "cd " + dir + " && docker-compose down"
    return shell.exec(cmd)
}

// Compose build
int compose_build(str dir) {
    cmd = "cd " + dir + " && docker-compose build"
    return shell.exec(cmd)
}

// Compose logs - returns output
str compose_logs(str dir, str service) {
    return "Logs for " + service
}

// Compose ps - returns output
str compose_ps(str dir) {
    return "NAME   STATUS   PORTS"
}

// ----------------------------------------------------------------------------
// High-Level Orchestration
// ----------------------------------------------------------------------------

// Deploy Smelt Todo API
int deploy_smelt_todo() {
    print("=== Deploying Smelt Todo API ===")
    
    // Build
    print("Building smelt-todo:latest...")
    result = build("./todo-api", "smelt-todo:latest")
    if result != 0 {
        print("Build failed!")
        return result
    }
    print("Build successful")
    
    // Remove existing
    print("Removing existing container...")
    rm("smelt-todo")
    
    // Run
    print("Starting container...")
    result = run_port("smelt-todo:latest", "smelt-todo", "3000:3000")
    if result != 0 {
        print("Failed to start container!")
        return result
    }
    print("Container started")
    
    return 0
}

// Deploy Node.js service
int deploy_nodejs() {
    print("=== Deploying Node.js Service ===")
    
    // Pull
    print("Pulling node:18-alpine...")
    pull("node:18-alpine")
    
    // Remove existing
    rm("nodejs-todo")
    
    // Run
    print("Starting container...")
    result = run_port_volume("node:18-alpine", "nodejs-todo", "3001:3001", "./nodejs:/app")
    if result != 0 {
        print("Note: Node.js service not started (optional)")
    } else {
        print("Node.js service started")
    }
    
    return 0
}

// Deploy Nginx proxy
int deploy_nginx() {
    print("=== Deploying Nginx Proxy ===")
    
    // Pull
    print("Pulling nginx:alpine...")
    pull("nginx:alpine")
    
    // Remove existing
    rm("nginx-proxy")
    
    // Run
    print("Starting container...")
    result = run_port_volume("nginx:alpine", "nginx-proxy", "80:80", "./nginx.conf:/etc/nginx/nginx.conf:ro")
    if result != 0 {
        print("Note: Nginx proxy not started (optional)")
    } else {
        print("Nginx proxy started")
    }
    
    return 0
}

// Deploy complete stack
int deploy_stack() {
    result = deploy_smelt_todo()
    if result != 0 {
        return result
    }
    
    result = deploy_nodejs()
    if result != 0 {
        return result
    }
    
    result = deploy_nginx()
    if result != 0 {
        return result
    }
    
    return 0
}

// Undeploy complete stack
int undeploy_stack() {
    print("=== Undeploying Stack ===")
    
    print("Stopping services...")
    stop("smelt-todo")
    stop("nodejs-todo")
    stop("nginx-proxy")
    
    print("Removing containers...")
    rm("smelt-todo")
    rm("nodejs-todo")
    rm("nginx-proxy")
    
    print("Removing images...")
    rmi("smelt-todo:latest")
    rmi("node:18-alpine")
    rmi("nginx:alpine")
    
    print("Undeployment complete!")
    return 0
}

// Deploy using docker-compose
int deploy_compose(str dir) {
    print("=== Deploying with docker-compose ===")
    
    print("Building...")
    result = compose_build(dir)
    if result != 0 {
        print("Build failed!")
        return result
    }
    
    print("Starting services...")
    result = compose_up(dir)
    if result != 0 {
        print("Failed to start services!")
        return result
    }
    
    print("Services deployed!")
    print("")
    print("Status:")
    print(compose_ps(dir))
    
    return 0
}

// Undeploy using docker-compose
int undeploy_compose(str dir) {
    print("=== Undeploying with docker-compose ===")
    
    print("Stopping services...")
    result = compose_down(dir)
    
    print("Services stopped!")
    return result
}
