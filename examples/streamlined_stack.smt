module main

// ============================================================================
// Streamlined Docker Orchestration
// Generates docker-compose.yml for microservice stack
// ============================================================================

// ----------------------------------------------------------------------------
// Docker Compose Generator
// ----------------------------------------------------------------------------
str generate_compose() {
    yml = "version: '3.8'\n"
    yml = yml + "\n"
    yml = yml + "services:\n"
    
    // Nginx reverse proxy
    yml = yml + "  nginx:\n"
    yml = yml + "    image: nginx:alpine\n"
    yml = yml + "    ports:\n"
    yml = yml + "      - \"80:80\"\n"
    yml = yml + "    volumes:\n"
    yml = yml + "      - ./nginx.conf:/etc/nginx/nginx.conf:ro\n"
    yml = yml + "    depends_on:\n"
    yml = yml + "      - smelt-api\n"
    yml = yml + "      - nodejs-todo\n"
    yml = yml + "    networks:\n"
    yml = yml + "      - app-network\n"
    yml = yml + "    restart: unless-stopped\n"
    yml = yml + "\n"
    
    // Smelt microservice
    yml = yml + "  smelt-api:\n"
    yml = yml + "    build:\n"
    yml = yml + "      context: .\n"
    yml = yml + "      dockerfile: Dockerfile.smelt\n"
    yml = yml + "    expose:\n"
    yml = yml + "      - \"3000\"\n"
    yml = yml + "    volumes:\n"
    yml = yml + "      - todo-data:/data\n"
    yml = yml + "    networks:\n"
    yml = yml + "      - app-network\n"
    yml = yml + "    healthcheck:\n"
    yml = yml + "      test: [\"CMD\", \"wget\", \"-q\", \"--spider\", \"http://localhost:3000/health\"]\n"
    yml = yml + "      interval: 10s\n"
    yml = yml + "      timeout: 5s\n"
    yml = yml + "      retries: 3\n"
    yml = yml + "    restart: unless-stopped\n"
    yml = yml + "\n"
    
    // Node.js todo service
    yml = yml + "  nodejs-todo:\n"
    yml = yml + "    image: node:18-alpine\n"
    yml = yml + "    working_dir: /app\n"
    yml = yml + "    command: node server.js\n"
    yml = yml + "    expose:\n"
    yml = yml + "      - \"3001\"\n"
    yml = yml + "    volumes:\n"
    yml = yml + "      - ./nodejs:/app\n"
    yml = yml + "      - node-modules:/app/node_modules\n"
    yml = yml + "    networks:\n"
    yml = yml + "      - app-network\n"
    yml = yml + "    healthcheck:\n"
    yml = yml + "      test: [\"CMD\", \"wget\", \"-q\", \"--spider\", \"http://localhost:3001/health\"]\n"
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

str generate_dockerfile_smelt() {
    df = "FROM alpine:latest\n"
    df = df + "\n"
    df = df + "RUN apk add --no-cache wget\n"
    df = df + "\n"
    df = df + "WORKDIR /app\n"
    df = df + "\n"
    df = df + "# Copy compiled Smelt binary\n"
    df = df + "COPY microservice /app/microservice\n"
    df = df + "RUN chmod +x /app/microservice\n"
    df = df + "\n"
    df = df + "VOLUME /data\n"
    df = df + "EXPOSE 3000\n"
    df = df + "\n"
    df = df + "CMD [\"/app/microservice\"]\n"
    
    return df
}

str generate_nodejs_server() {
    js = "const http = require('http');\n"
    js = js + "\n"
    js = js + "let todos = [];\n"
    js = js + "let nextId = 1;\n"
    js = js + "\n"
    js = js + "const server = http.createServer((req, res) => {\n"
    js = js + "    const url = new URL(req.url, 'http://localhost:3001');\n"
    js = js + "    \n"
    js = js + "    // Health check\n"
    js = js + "    if (url.pathname === '/health') {\n"
    js = js + "        res.writeHead(200, {'Content-Type': 'application/json'});\n"
    js = js + "        res.end(JSON.stringify({status: 'healthy', service: 'nodejs-todo'}));\n"
    js = js + "        return;\n"
    js = js + "    }\n"
    js = js + "    \n"
    js = js + "    // CORS\n"
    js = js + "    res.setHeader('Access-Control-Allow-Origin', '*');\n"
    js = js + "    res.setHeader('Content-Type', 'application/json');\n"
    js = js + "    \n"
    js = js + "    // GET /todos\n"
    js = js + "    if (req.method === 'GET' && url.pathname === '/todos') {\n"
    js = js + "        res.writeHead(200);\n"
    js = js + "        res.end(JSON.stringify(todos));\n"
    js = js + "        return;\n"
    js = js + "    }\n"
    js = js + "    \n"
    js = js + "    // POST /todos\n"
    js = js + "    if (req.method === 'POST' && url.pathname === '/todos') {\n"
    js = js + "        let body = '';\n"
    js = js + "        req.on('data', chunk => body += chunk);\n"
    js = js + "        req.on('end', () => {\n"
    js = js + "            const todo = {id: nextId++, title: 'New Todo', done: false};\n"
    js = js + "            todos.push(todo);\n"
    js = js + "            res.writeHead(201);\n"
    js = js + "            res.end(JSON.stringify(todo));\n"
    js = js + "        });\n"
    js = js + "        return;\n"
    js = js + "    }\n"
    js = js + "    \n"
    js = js + "    // 404\n"
    js = js + "    res.writeHead(404);\n"
    js = js + "    res.end(JSON.stringify({error: 'Not found'}));\n"
    js = js + "});\n"
    js = js + "\n"
    js = js + "server.listen(3001, () => {\n"
    js = js + "    console.log('Node.js Todo service running on port 3001');\n"
    js = js + "});\n"
    
    return js
}

str generate_makefile() {
    mk = "all: build up\n"
    mk = mk + "\n"
    mk = mk + "# Build Smelt microservice\n"
    mk = mk + "build:\n"
    mk = mk + "\tsmelt build microservice.smt\n"
    mk = mk + "\tcp build/app ./microservice\n"
    mk = mk + "\n"
    mk = mk + "# Start all services\n"
    mk = mk + "up:\n"
    mk = mk + "\tdocker-compose up -d\n"
    mk = mk + "\n"
    mk = mk + "# Stop all services\n"
    mk = mk + "down:\n"
    mk = mk + "\tdocker-compose down\n"
    mk = mk + "\n"
    mk = mk + "# View logs\n"
    mk = mk + "logs:\n"
    mk = mk + "\tdocker-compose logs -f\n"
    mk = mk + "\n"
    mk = mk + "# Health check\n"
    mk = mk + "health:\n"
    mk = mk + "\tcurl http://localhost/health\n"
    mk = mk + "\tcurl http://localhost/api/smelt/health\n"
    mk = mk + "\tcurl http://localhost/api/nodejs/health\n"
    mk = mk + "\n"
    mk = mk + "# Test CRUD\n"
    mk = mk + "test:\n"
    mk = mk + "\t@echo \"Creating todo...\"\n"
    mk = mk + "\tcurl -X POST http://localhost/api/smelt/todos\n"
    mk = mk + "\t@echo \"\nListing todos...\"\n"
    mk = mk + "\tcurl http://localhost/api/smelt/todos\n"
    mk = mk + "\n"
    mk = mk + "# Clean up\n"
    mk = mk + "clean:\n"
    mk = mk + "\tdocker-compose down -v\n"
    mk = mk + "\trm -f microservice\n"
    mk = mk + "\n"
    mk = mk + ".PHONY: all build up down logs health test clean\n"
    
    return mk
}

// ----------------------------------------------------------------------------
// Main
// ----------------------------------------------------------------------------
int main() {
    print("=== Streamlined Microservice Stack Generator ===")
    print("")
    print("Generating deployment files...")
    print("")
    
    // Generate docker-compose.yml
    print("--- docker-compose.yml ---")
    print(generate_compose())
    print("")
    
    // Generate nginx.conf
    print("--- nginx.conf ---")
    print(generate_nginx_config())
    print("")
    
    // Generate Dockerfile.smelt
    print("--- Dockerfile.smelt ---")
    print(generate_dockerfile_smelt())
    print("")
    
    // Generate Node.js server
    print("--- nodejs/server.js ---")
    print(generate_nodejs_server())
    print("")
    
    // Generate Makefile
    print("--- Makefile ---")
    print(generate_makefile())
    print("")
    
    print("=== Setup Instructions ===")
    print("1. mkdir -p nodejs")
    print("2. Save nodejs/server.js to nodejs/ directory")
    print("3. Build Smelt binary: smelt build microservice.smt")
    print("4. Copy binary: cp build/app ./microservice")
    print("5. Start stack: docker-compose up -d")
    print("6. Test: curl http://localhost/health")
    print("")
    print("=== Architecture ===")
    print("")
    print("  Internet")
    print("      |")
    print("      v")
    print("  +---------+")
    print("  |  Nginx  |  Port 80")
    print("  +----+----+")
    print("       |")
    print("       +----------------+")
    print("       |                |")
    print("       v                v")
    print("  +---------+      +-----------+")
    print("  |  Smelt  |      |  Node.js  |")
    print("  |  :3000  |      |  :3001    |")
    print("  +----+----+      +-----+-----+")
    print("       |                 |")
    print("       +--------+--------+")
    print("                |")
    print("                v")
    print("         +-------------+")
    print("         |   Volumes   |")
    print("         | todo-data   |")
    print("         +-------------+")
    print("")
    
    return 0
}
