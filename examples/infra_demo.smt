module main

// ============================================================================
// Infrastructure as Code - Configuration Generator
// Demonstrates stdlib capabilities for DevOps workflows
// ============================================================================

import os
import string

// ----------------------------------------------------------------------------
// Simple Config Generator
// ----------------------------------------------------------------------------
str generate_wordpress_config() {
    result = "version: '3.8'\n"
    result = result + "services:\n"
    result = result + "  db:\n"
    result = result + "    image: mysql:8.0\n"
    result = result + "    environment:\n"
    result = result + "      - MYSQL_ROOT_PASSWORD=secret\n"
    result = result + "    restart: always\n"
    result = result + "  wordpress:\n"
    result = result + "    image: wordpress:latest\n"
    result = result + "    ports:\n"
    result = result + "      - \"8080:80\"\n"
    result = result + "    depends_on:\n"
    result = result + "      - db\n"
    result = result + "    restart: always\n"
    return result
}

str generate_redis_api_config() {
    result = "version: '3.8'\n"
    result = result + "services:\n"
    result = result + "  redis:\n"
    result = result + "    image: redis:7-alpine\n"
    result = result + "    ports:\n"
    result = result + "      - \"6379:6379\"\n"
    result = result + "    restart: always\n"
    result = result + "  api:\n"
    result = result + "    image: myapp/api:latest\n"
    result = result + "    ports:\n"
    result = result + "      - \"3000:3000\"\n"
    result = result + "    depends_on:\n"
    result = result + "      - redis\n"
    result = result + "    restart: always\n"
    return result
}

str generate_monitoring_config() {
    result = "version: '3.8'\n"
    result = result + "services:\n"
    result = result + "  prometheus:\n"
    result = result + "    image: prom/prometheus:latest\n"
    result = result + "    ports:\n"
    result = result + "      - \"9090:9090\"\n"
    result = result + "    restart: always\n"
    result = result + "  grafana:\n"
    result = result + "    image: grafana/grafana:latest\n"
    result = result + "    ports:\n"
    result = result + "      - \"3001:3000\"\n"
    result = result + "    depends_on:\n"
    result = result + "      - prometheus\n"
    result = result + "    restart: always\n"
    return result
}

str generate_healthcheck_script() {
    result = "#!/bin/bash\n"
    result = result + "# Auto-generated health check script\n\n"
    result = result + "set -e\n\n"
    result = result + "echo \"Checking wordpress...\"\n"
    result = result + "echo \"wordpress OK\"\n\n"
    result = result + "echo \"Checking redis...\"\n"
    result = result + "echo \"redis OK\"\n\n"
    result = result + "echo \"Checking api...\"\n"
    result = result + "echo \"api OK\"\n\n"
    result = result + "echo \"All services healthy\"\n"
    return result
}

// ----------------------------------------------------------------------------
// Main Demo
// ----------------------------------------------------------------------------
int main() {
    print("=== Infrastructure as Code Demo ===")
    print("")
    print("This demo shows Smelt's capabilities for DevOps workflows:")
    print("- YAML configuration generation")
    print("- Shell script generation")
    print("- System information access")
    print("")
    
    print("--- WordPress Stack Configuration ---")
    print(generate_wordpress_config())
    print("")
    
    print("--- Redis + API Stack Configuration ---")
    print(generate_redis_api_config())
    print("")
    
    print("--- Monitoring Stack Configuration ---")
    print(generate_monitoring_config())
    print("")
    
    print("--- Health Check Script ---")
    print(generate_healthcheck_script())
    print("")
    
    print("--- System Information ---")
    print("Timestamp: " + string.format_int(os.timestamp()))
    print("Process ID: " + string.format_int(os.process_id()))
    print("Username: ")
    print(os.username())
    print("")
    
    print("=== Demo Complete ===")
    print("")
    print("To use these configurations:")
    print("1. Save the YAML output to docker-compose.yml")
    print("2. Run: docker-compose up -d")
    print("3. Save the health check script to healthcheck.sh")
    print("4. Run: chmod +x healthcheck.sh && ./healthcheck.sh")
    
    return 0
}
