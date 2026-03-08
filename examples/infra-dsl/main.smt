module main

// ============================================================================
// Infrastructure as Code - Simple Docker Config Generator
// Generates Dockerfile and docker-compose.yml from Smelt definitions
// ============================================================================

import os
import string

// ----------------------------------------------------------------------------
// Generate Smelt Todo API Dockerfile
// ----------------------------------------------------------------------------
str generate_smelt_dockerfile() {
    df = "FROM trafexofive/smelt:latest AS builder\n"
    df = df + "WORKDIR /app\n"
    df = df + "COPY main.smt .\n"
    df = df + "RUN smelt build main.smt\n"
    df = df + "\n"
    df = df + "FROM alpine:latest\n"
    df = df + "RUN apk add --no-cache wget\n"
    df = df + "WORKDIR /app\n"
    df = df + "COPY --from=builder /app/build/app /app/todo-api\n"
    df = df + "EXPOSE 3000\n"
    df = df + "HEALTHCHECK --interval=10s --timeout=5s --retries=3 CMD wget -q --spider http://localhost:3000/health || exit 1\n"
    df = df + "CMD [\"/app/todo-api\"]\n"
    return df
}

// ----------------------------------------------------------------------------
// Generate Node.js Service Dockerfile
// ----------------------------------------------------------------------------
str generate_nodejs_dockerfile() {
    df = "FROM node:18-alpine\n"
    df = df + "WORKDIR /app\n"
    df = df + "COPY package.json .\n"
    df = df + "RUN npm install\n"
    df = df + "COPY . .\n"
    df = df + "EXPOSE 3001\n"
    df = df + "ENV NODE_ENV=production\n"
    df = df + "HEALTHCHECK --interval=10s --timeout=5s --retries=3 CMD wget -q --spider http://localhost:3001/health || exit 1\n"
    df = df + "CMD [\"node\", \"server.js\"]\n"
    return df
}

// ----------------------------------------------------------------------------
// Generate Nginx Dockerfile
// ----------------------------------------------------------------------------
str generate_nginx_dockerfile() {
    df = "FROM nginx:alpine\n"
    df = df + "COPY nginx.conf /etc/nginx/nginx.conf\n"
    df = df + "EXPOSE 80\n"
    df = df + "HEALTHCHECK --interval=10s --timeout=5s --retries=3 CMD wget -q --spider http://localhost/health || exit 1\n"
    df = df + "CMD [\"nginx\", \"-g\", \"daemon off;\"]\n"
    return df
}

// ----------------------------------------------------------------------------
// Generate docker-compose.yml
// ----------------------------------------------------------------------------
str generate_compose() {
    yml = "version: '3.8'\n"
    yml = yml + "\n"
    yml = yml + "services:\n"
    
    // Smelt API
    yml = yml + "  smelt-api:\n"
    yml = yml + "    build:\n"
    yml = yml + "      context: ./todo-api\n"
    yml = yml + "      dockerfile: Dockerfile\n"
    yml = yml + "    ports:\n"
    yml = yml + "      - \"3000:3000\"\n"
    yml = yml + "    volumes:\n"
    yml = yml + "      - todo-data:/app/data\n"
    yml = yml + "    environment:\n"
    yml = yml + "      - ENV=production\n"
    yml = yml + "      - LOG_LEVEL=info\n"
    yml = yml + "    networks:\n"
    yml = yml + "      - app-network\n"
    yml = yml + "    healthcheck:\n"
    yml = yml + "      test: [\"CMD\", \"wget\", \"-q\", \"--spider\", \"http://localhost:3000/health\"]\n"
    yml = yml + "      interval: 10s\n"
    yml = yml + "      timeout: 5s\n"
    yml = yml + "      retries: 3\n"
    yml = yml + "    restart: unless-stopped\n"
    yml = yml + "\n"
    
    // Node.js service
    yml = yml + "  nodejs-todo:\n"
    yml = yml + "    build:\n"
    yml = yml + "      context: ./nodejs\n"
    yml = yml + "      dockerfile: Dockerfile\n"
    yml = yml + "    ports:\n"
    yml = yml + "      - \"3001:3001\"\n"
    yml = yml + "    volumes:\n"
    yml = yml + "      - ./nodejs:/app\n"
    yml = yml + "      - node-modules:/app/node_modules\n"
    yml = yml + "    environment:\n"
    yml = yml + "      - NODE_ENV=production\n"
    yml = yml + "    depends_on:\n"
    yml = yml + "      - smelt-api\n"
    yml = yml + "    networks:\n"
    yml = yml + "      - app-network\n"
    yml = yml + "    healthcheck:\n"
    yml = yml + "      test: [\"CMD\", \"wget\", \"-q\", \"--spider\", \"http://localhost:3001/health\"]\n"
    yml = yml + "      interval: 10s\n"
    yml = yml + "      timeout: 5s\n"
    yml = yml + "      retries: 3\n"
    yml = yml + "    restart: unless-stopped\n"
    yml = yml + "\n"
    
    // Nginx proxy
    yml = yml + "  nginx-proxy:\n"
    yml = yml + "    build:\n"
    yml = yml + "      context: ./nginx\n"
    yml = yml + "      dockerfile: Dockerfile\n"
    yml = yml + "    ports:\n"
    yml = yml + "      - \"80:80\"\n"
    yml = yml + "    volumes:\n"
    yml = yml + "      - ./nginx.conf:/etc/nginx/nginx.conf:ro\n"
    yml = yml + "    depends_on:\n"
    yml = yml + "      - smelt-api\n"
    yml = yml + "      - nodejs-todo\n"
    yml = yml + "    networks:\n"
    yml = yml + "      - app-network\n"
    yml = yml + "    healthcheck:\n"
    yml = yml + "      test: [\"CMD\", \"wget\", \"-q\", \"--spider\", \"http://localhost/health\"]\n"
    yml = yml + "      interval: 10s\n"
    yml = yml + "      timeout: 5s\n"
    yml = yml + "      retries: 3\n"
    yml = yml + "    restart: unless-stopped\n"
    yml = yml + "\n"
    
    // Networks
    yml = yml + "networks:\n"
    yml = yml + "  app-network:\n"
    yml = yml + "    driver: bridge\n"
    yml = yml + "\n"
    
    // Volumes
    yml = yml + "volumes:\n"
    yml = yml + "  todo-data:\n"
    yml = yml + "  node-modules:\n"
    
    return yml
}

// ----------------------------------------------------------------------------
// Generate nginx.conf
// ----------------------------------------------------------------------------
str generate_nginx_config() {
    conf = "events {\n"
    conf = conf + "    worker_connections 1024;\n"
    conf = conf + "}\n"
    conf = conf + "\n"
    conf = conf + "http {\n"
    conf = conf + "    upstream smelt_backend {\n"
    conf = conf + "        server smelt-api:3000;\n"
    conf = conf + "    }\n"
    conf = conf + "\n"
    conf = conf + "    upstream nodejs_backend {\n"
    conf = conf + "        server nodejs-todo:3001;\n"
    conf = conf + "    }\n"
    conf = conf + "\n"
    conf = conf + "    server {\n"
    conf = conf + "        listen 80;\n"
    conf = conf + "        server_name localhost;\n"
    conf = conf + "\n"
    conf = conf + "        # Smelt API routes\n"
    conf = conf + "        location /api/smelt {\n"
    conf = conf + "            proxy_pass http://smelt_backend;\n"
    conf = conf + "            proxy_set_header Host $host;\n"
    conf = conf + "            proxy_set_header X-Real-IP $remote_addr;\n"
    conf = conf + "        }\n"
    conf = conf + "\n"
    conf = conf + "        # Node.js routes\n"
    conf = conf + "        location /api/nodejs {\n"
    conf = conf + "            proxy_pass http://nodejs_backend;\n"
    conf = conf + "            proxy_set_header Host $host;\n"
    conf = conf + "            proxy_set_header X-Real-IP $remote_addr;\n"
    conf = conf + "        }\n"
    conf = conf + "\n"
    conf = conf + "        # Health check endpoint\n"
    conf = conf + "        location /health {\n"
    conf = conf + "            return 200 '{\"status\":\"healthy\"}';\n"
    conf = conf + "            add_header Content-Type application/json;\n"
    conf = conf + "        }\n"
    conf = conf + "    }\n"
    conf = conf + "}\n"
    return conf
}

// ----------------------------------------------------------------------------
// Generate package.json for Node.js
// ----------------------------------------------------------------------------
str generate_package_json() {
    pkg = "{\n"
    pkg = pkg + "  \"name\": \"nodejs-todo\",\n"
    pkg = pkg + "  \"version\": \"1.0.0\",\n"
    pkg = pkg + "  \"main\": \"server.js\",\n"
    pkg = pkg + "  \"scripts\": {\n"
    pkg = pkg + "    \"start\": \"node server.js\"\n"
    pkg = pkg + "  },\n"
    pkg = pkg + "  \"dependencies\": {\n"
    pkg = pkg + "    \"express\": \"^4.18.0\"\n"
    pkg = pkg + "  }\n"
    pkg = pkg + "}\n"
    return pkg
}

// ----------------------------------------------------------------------------
// Generate Node.js server.js
// ----------------------------------------------------------------------------
str generate_nodejs_server() {
    js = "const express = require('express');\n"
    js = js + "const app = express();\n"
    js = js + "const PORT = 3001;\n"
    js = js + "\n"
    js = js + "app.use(express.json());\n"
    js = js + "\n"
    js = js + "// Health check\n"
    js = js + "app.get('/health', (req, res) => {\n"
    js = js + "    res.json({ status: 'healthy', service: 'nodejs-todo' });\n"
    js = js + "});\n"
    js = js + "\n"
    js = js + "// Get all todos\n"
    js = js + "app.get('/todos', (req, res) => {\n"
    js = js + "    res.json([]);\n"
    js = js + "});\n"
    js = js + "\n"
    js = js + "// Create todo\n"
    js = js + "app.post('/todos', (req, res) => {\n"
    js = js + "    res.status(201).json({ id: 1, title: 'New Todo', done: false });\n"
    js = js + "});\n"
    js = js + "\n"
    js = js + "app.listen(PORT, () => {\n"
    js = js + "    console.log('Node.js Todo service running on port ' + PORT);\n"
    js = js + "});\n"
    return js
}

// ----------------------------------------------------------------------------
// Main
// ============================================================================
int main() {
    print("=== Infrastructure as Code - Docker Config Generator ===")
    print("")
    print("Timestamp: " + string.format_int(os.timestamp()))
    print("Process ID: " + string.format_int(os.process_id()))
    print("")
    
    // Generate Dockerfiles
    print("=== Generating Dockerfiles ===")
    print("")
    
    print("--- todo-api/Dockerfile ---")
    print(generate_smelt_dockerfile())
    print("")
    
    print("--- nodejs/Dockerfile ---")
    print(generate_nodejs_dockerfile())
    print("")
    
    print("--- nginx/Dockerfile ---")
    print(generate_nginx_dockerfile())
    print("")
    
    // Generate docker-compose.yml
    print("=== Generating docker-compose.yml ===")
    print("")
    print(generate_compose())
    print("")
    
    // Generate nginx.conf
    print("=== Generating nginx.conf ===")
    print("")
    print(generate_nginx_config())
    print("")
    
    // Generate Node.js files
    print("=== Generating Node.js Files ===")
    print("")
    
    print("--- nodejs/package.json ---")
    print(generate_package_json())
    print("")
    
    print("--- nodejs/server.js ---")
    print(generate_nodejs_server())
    print("")
    
    // Print summary
    print("=== Infrastructure Summary ===")
    print("")
    print("Services:")
    print("  - smelt-api (Smelt Todo API on :3000)")
    print("  - nodejs-todo (Node.js service on :3001)")
    print("  - nginx-proxy (Reverse proxy on :80)")
    print("")
    print("Network: app-network (bridge)")
    print("")
    print("Volumes:")
    print("  - todo-data (persistent storage)")
    print("  - node-modules (npm cache)")
    print("")
    print("=== Generated Files ===")
    print("  - todo-api/Dockerfile")
    print("  - todo-api/main.smt")
    print("  - nodejs/Dockerfile")
    print("  - nodejs/package.json")
    print("  - nodejs/server.js")
    print("  - nginx/Dockerfile")
    print("  - nginx/nginx.conf")
    print("  - docker-compose.yml")
    print("")
    print("=== Deployment Instructions ===")
    print("")
    print("1. Create directory structure:")
    print("   mkdir -p todo-api nodejs nginx")
    print("")
    print("2. Save generated files to respective directories")
    print("")
    print("3. Build and deploy:")
    print("   docker-compose build")
    print("   docker-compose up -d")
    print("")
    print("4. Check status:")
    print("   docker-compose ps")
    print("")
    print("5. View logs:")
    print("   docker-compose logs -f")
    print("")
    print("6. Access services:")
    print("   - API: http://localhost:3000/")
    print("   - Node.js: http://localhost:3001/")
    print("   - Proxy: http://localhost:80/")
    print("   - Health: http://localhost/health")
    print("")
    print("7. Stop services:")
    print("   docker-compose down")
    print("")
    
    return 0
}
