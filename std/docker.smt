module docker

// ============================================================================
// Smelt Standard Library - Docker Module
// Docker Engine API client for container management
// Uses HTTP over Unix socket
// ============================================================================

import json
import http

// ----------------------------------------------------------------------------
// Container State
// ----------------------------------------------------------------------------
instance Container {
    str id
    str name
    str image
    str status
    int created
    str command
}

// ----------------------------------------------------------------------------
// Container Config
// ----------------------------------------------------------------------------
instance ContainerConfig {
    str image
    str name
    str[] cmd
    str[] env
    str[] ports
    str[] volumes
    str network
    bool auto_remove

    ContainerConfig new(str img) {
        self.image = img
        self.name = ""
        self.cmd = []
        self.env = []
        self.ports = []
        self.volumes = []
        self.network = "bridge"
        self.auto_remove = false
    }

    ContainerConfig with_name(self, str n) {
        self.name = n
        return self
    }

    ContainerConfig with_cmd(self, str[] c) {
        self.cmd = c
        return self
    }

    ContainerConfig with_env(self, str[] e) {
        self.env = e
        return self
    }

    ContainerConfig with_port(self, str port) {
        self.ports.push(port)
        return self
    }

    ContainerConfig with_volume(self, str vol) {
        self.volumes.push(vol)
        return self
    }

    ContainerConfig with_network(self, str net) {
        self.network = net
        return self
    }

    ContainerConfig auto_remove(self, bool ar) {
        self.auto_remove = ar
        return self
    }
}

// ----------------------------------------------------------------------------
// HTTP Response
// ----------------------------------------------------------------------------
instance HttpResponse {
    int status
    str body
}

HttpResponse http_response_new() {
    r = HttpResponse.new()
    r.status = 0
    r.body = ""
    return r
}

// ----------------------------------------------------------------------------
// Docker Client
// ----------------------------------------------------------------------------
instance DockerClient {
    str socket_path
    int timeout

    DockerClient new() {
        self.socket_path = "/var/run/docker.sock"
        self.timeout = 30
    }

    DockerClient with_socket(self, str path) {
        self.socket_path = path
        return self
    }

    DockerClient with_timeout(self, int t) {
        self.timeout = t
        return self
    }

    // Make HTTP request to Docker API
    HttpResponse docker_request(self, str method, str path, str body) {
        // Docker API uses HTTP over Unix socket
        // Format: GET /containers/json HTTP/1.1\r\nHost: localhost\r\n\r\n
        
        url = "http://localhost" + path
        
        if method == "GET" {
            resp = http.get(url)
        } else if method == "POST" {
            resp = http.post(url, body)
        } else if method == "DELETE" {
            resp = http.delete(url)
        } else {
            resp = http_response_new()
        }
        
        return resp
    }

    // Check Docker daemon connectivity
    bool ping(self) {
        resp = self.docker_request("GET", "/_ping", "")
        return resp.status == 200
    }

    // Get Docker version info
    str version_info(self) {
        resp = self.docker_request("GET", "/version", "")
        if resp.status == 200 {
            return resp.body
        }
        return ""
    }

    // List containers
    Container[] list_containers(self, bool all) {
        path = "/containers/json?all="
        if all {
            path = path + "true"
        } else {
            path = path + "false"
        }
        
        resp = self.docker_request("GET", path, "")
        if resp.status != 200 {
            return []
        }
        
        // Parse JSON response
        doc = json.parse(resp.body)
        containers = []
        
        // Simplified parsing - would need proper JSON array iteration
        return containers
    }

    // Get container by ID or name
    Container get_container(self, str id_or_name) {
        path = "/containers/" + id_or_name + "/json"
        resp = self.docker_request("GET", path, "")
        
        container = Container.new()
        if resp.status == 200 {
            doc = json.parse(resp.body)
            // Parse container details from JSON
            container.id = id_or_name
        }
        return container
    }

    // Create container
    str create_container(self, ContainerConfig config) {
        // Build JSON config
        body = docker_config_to_json(config)
        
        path = "/containers/create"
        resp = self.docker_request("POST", path, body)
        
        if resp.status == 201 {
            doc = json.parse(resp.body)
            id_val = json.json_get(doc, "Id")
            return json.json_as_string(id_val)
        }
        return ""
    }

    // Start container
    bool start_container(self, str id) {
        path = "/containers/" + id + "/start"
        resp = self.docker_request("POST", path, "")
        return resp.status == 204 or resp.status == 304
    }

    // Stop container
    bool stop_container(self, str id, int timeout) {
        path = "/containers/" + id + "/stop?t=" + format_int(timeout)
        resp = self.docker_request("POST", path, "")
        return resp.status == 204 or resp.status == 304
    }

    // Restart container
    bool restart_container(self, str id, int timeout) {
        path = "/containers/" + id + "/restart?t=" + format_int(timeout)
        resp = self.docker_request("POST", path, "")
        return resp.status == 204
    }

    // Remove container
    bool remove_container(self, str id, bool force) {
        path = "/containers/" + id + "?force="
        if force {
            path = path + "true"
        } else {
            path = path + "false"
        }
        resp = self.docker_request("DELETE", path, "")
        return resp.status == 204
    }

    // Get container logs
    str logs(self, str id, bool stdout, bool stderr) {
        path = "/containers/" + id + "/logs?stdout="
        if stdout {
            path = path + "true&stderr="
        } else {
            path = path + "false&stderr="
        }
        if stderr {
            path = path + "true"
        } else {
            path = path + "false"
        }
        
        resp = self.docker_request("GET", path, "")
        return resp.body
    }

    // Get container stats
    str stats(self, str id) {
        path = "/containers/" + id + "/stats?stream=false"
        resp = self.docker_request("GET", path, "")
        return resp.body
    }

    // Pull image
    bool pull_image(self, str name, str tag) {
        path = "/images/create?fromImage=" + name + "&tag=" + tag
        resp = self.docker_request("POST", path, "")
        return resp.status == 200
    }

    // List images
    str[] list_images(self) {
        resp = self.docker_request("GET", "/images/json", "")
        return []
    }

    // Remove image
    bool remove_image(self, str name, bool force) {
        path = "/images/" + name
        if force {
            path = path + "?force=true"
        }
        resp = self.docker_request("DELETE", path, "")
        return resp.status == 200
    }
}

// Convert ContainerConfig to JSON
str docker_config_to_json(ContainerConfig config) {
    // Build JSON manually
    result = "{"
    result = result + "\"Image\":\"" + config.image + "\""
    
    if config.name != "" {
        result = result + ",\"name\":\"" + config.name + "\""
    }
    
    // Add Cmd array
    result = result + ",\"Cmd\":["
    for i in 0..config.cmd.len() {
        if i > 0 {
            result = result + ","
        }
        result = result + "\"" + config.cmd[i] + "\""
    }
    result = result + "]"
    
    // Add Env array
    result = result + ",\"Env\":["
    for i in 0..config.env.len() {
        if i > 0 {
            result = result + ","
        }
        result = result + "\"" + config.env[i] + "\""
    }
    result = result + "]"
    
    // Add ExposedPorts
    if config.ports.len() > 0 {
        result = result + ",\"ExposedPorts\":{"
        for i in 0..config.ports.len() {
            if i > 0 {
                result = result + ","
            }
            result = result + "\"" + config.ports[i] + "/tcp\":{}"
        }
        result = result + "}"
    }
    
    result = result + "}"
    return result
}

// ----------------------------------------------------------------------------
// High-Level Convenience Functions
// ----------------------------------------------------------------------------

// Global default client
DockerClient default_client = DockerClient.new()

// Quick container operations
bool run(str image) {
    config = ContainerConfig.new(image)
    config = config.with_cmd(args)
    id = default_client.create_container(config)
    if id != "" {
        return default_client.start_container(id)
    }
    return false
}

bool stop(str name_or_id) {
    return default_client.stop_container(name_or_id, 10)
}

bool remove(str name_or_id, bool force) {
    return default_client.remove_container(name_or_id, force)
}

str logs(str name_or_id) {
    return default_client.logs(name_or_id, true, true)
}

Container[] ps(bool all) {
    return default_client.list_containers(all)
}

// Container builder pattern
instance ContainerBuilder {
    ContainerConfig config
    DockerClient client

    ContainerBuilder new(str image) {
        self.config = ContainerConfig.new(image)
        self.client = DockerClient.new()
    }

    ContainerBuilder name(self, str n) {
        self.config = self.config.with_name(n)
        return self
    }

    ContainerBuilder env(self, str[] e) {
        self.config = self.config.with_env(e)
        return self
    }

    ContainerBuilder port(self, str p) {
        self.config = self.config.with_port(p)
        return self
    }

    ContainerBuilder volume(self, str v) {
        self.config = self.config.with_volume(v)
        return self
    }

    ContainerBuilder network(self, str n) {
        self.config = self.config.with_network(n)
        return self
    }

    ContainerBuilder auto_remove(self) {
        self.config = self.config.auto_remove(true)
        return self
    }

    str start(self) {
        id = self.client.create_container(self.config)
        if id != "" {
            if self.client.start_container(id) {
                return id
            }
        }
        return ""
    }
}
