module docker

// ============================================================================
// Smelt Docker Client - Direct Docker Engine API via curl
// Uses HTTP over Unix socket to control Docker daemon
// ============================================================================

import client
import string
import os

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

    // Make HTTP request to Docker API via curl
    str _request(self, str method, str path, str body) {
        // Use curl with Unix socket
        socket = "--unix-socket " + self.socket_path
        
        if method == "GET" {
            cmd = "curl -s " + socket + " http://localhost" + path
            return shell.exec(cmd)
        } else if method == "POST" {
            if body != "" {
                cmd = "curl -s -X POST " + socket + " -H \"Content-Type: application/json\" -d \"" + body + "\" http://localhost" + path
            } else {
                cmd = "curl -s -X POST " + socket + " http://localhost" + path
            }
            return shell.exec(cmd)
        } else if method == "DELETE" {
            cmd = "curl -s -X DELETE " + socket + " http://localhost" + path
            return shell.exec(cmd)
        }
        return ""
    }

    // Check if Docker daemon is running
    bool ping(self) {
        resp = self._request("GET", "/_ping", "")
        return resp != ""
    }

    // Get Docker version
    str version(self) {
        return self._request("GET", "/version", "")
    }

    // List containers
    str list_containers(self, bool all) {
        filter = "false"
        if all {
            filter = "true"
        }
        return self._request("GET", "/containers/json?all=" + filter, "")
    }

    // Inspect container
    str inspect_container(self, str id) {
        return self._request("GET", "/containers/" + id + "/json", "")
    }

    // Create container from image
    str create_container(self, str image, str name, str cmd) {
        // Build JSON body manually
        body = "{\"Image\":\"" + image + "\""
        
        if name != "" {
            body = body + ",\"name\":\"" + name + "\""
        }
        
        if cmd != "" {
            body = body + ",\"Cmd\":[\"sh\",\"-c\",\"" + cmd + "\"]"
        }
        
        body = body + "}"
        
        return self._request("POST", "/containers/create", body)
    }

    // Start container
    bool start_container(self, str id) {
        resp = self._request("POST", "/containers/" + id + "/start", "")
        return resp != ""
    }

    // Stop container
    bool stop_container(self, str id, int timeout) {
        path = "/containers/" + id + "/stop?t=" + format_int(timeout)
        resp = self._request("POST", path, "")
        return resp != ""
    }

    // Remove container
    bool remove_container(self, str id, bool force) {
        force_str = "false"
        if force {
            force_str = "true"
        }
        path = "/containers/" + id + "?force=" + force_str + "&v=true"
        resp = self._request("DELETE", path, "")
        return resp != ""
    }

    // Get container logs
    str logs(self, str id) {
        return self._request("GET", "/containers/" + id + "/logs?stdout=1&stderr=1", "")
    }

    // Pull image
    bool pull_image(self, str image, str tag) {
        path = "/images/create?fromImage=" + image + "&tag=" + tag
        resp = self._request("POST", path, "")
        return resp != ""
    }

    // List images
    str list_images(self) {
        return self._request("GET", "/images/json", "")
    }

    // Remove image
    bool remove_image(self, str name) {
        resp = self._request("DELETE", "/images/" + name + "?force=true", "")
        return resp != ""
    }

    // Create network
    str create_network(self, str name, str driver) {
        body = "{\"Name\":\"" + name + "\",\"Driver\":\"" + driver + "\"}"
        return self._request("POST", "/networks/create", body)
    }

    // List networks
    str list_networks(self) {
        return self._request("GET", "/networks", "")
    }

    // Remove network
    bool remove_network(self, str name) {
        resp = self._request("DELETE", "/networks/" + name, "")
        return resp != ""
    }

    // Connect container to network
    bool connect_network(self, str network, str container) {
        body = "{\"Container\":\"" + container + "\"}"
        resp = self._request("POST", "/networks/" + network + "/connect", body)
        return resp != ""
    }

    // Disconnect container from network
    bool disconnect_network(self, str network, str container) {
        body = "{\"Container\":\"" + container + "\"}"
        resp = self._request("POST", "/networks/" + network + "/disconnect", body)
        return resp != ""
    }

    // Create volume
    str create_volume(self, str name, str driver) {
        body = "{\"Name\":\"" + name + "\",\"Driver\":\"" + driver + "\"}"
        return self._request("POST", "/volumes/create", body)
    }

    // List volumes
    str list_volumes(self) {
        return self._request("GET", "/volumes", "")
    }

    // Remove volume
    bool remove_volume(self, str name) {
        resp = self._request("DELETE", "/volumes/" + name + "?force=true", "")
        return resp != ""
    }

    // Get container stats
    str stats(self, str id) {
        return self._request("GET", "/containers/" + id + "/stats?stream=0", "")
    }
}

// ----------------------------------------------------------------------------
// Container Manager - Higher Level Abstraction
// ----------------------------------------------------------------------------
instance ContainerManager {
    DockerClient client
    str network
    str volume

    ContainerManager new() {
        self.client = DockerClient.new()
        self.network = ""
        self.volume = ""
    }

    // Initialize infrastructure
    bool setup(self, str net_name, str vol_name) {
        // Create network
        print("Creating network: " + net_name)
        self.network = self.client.create_network(net_name, "bridge")
        
        // Create volume
        print("Creating volume: " + vol_name)
        self.volume = self.client.create_volume(vol_name, "local")
        
        return true
    }

    // Deploy a service
    str deploy(self, str name, str image, str cmd) {
        print("Deploying " + name + " from " + image)
        
        // Create container
        container_id = self.client.create_container(image, name, cmd)
        
        if container_id == "" {
            print("  FAILED to create container")
            return ""
        }
        
        print("  Created: " + container_id)
        
        // Connect to network
        if self.network != "" {
            self.client.connect_network(self.network, container_id)
        }
        
        // Start container
        if self.client.start_container(container_id) {
            print("  Started successfully")
            return container_id
        }
        
        print("  FAILED to start")
        return ""
    }

    // Stop and remove service
    bool undeploy(self, str id) {
        print("Stopping " + id)
        self.client.stop_container(id, 10)
        
        print("Removing " + id)
        return self.client.remove_container(id, true)
    }

    // Cleanup all resources
    bool teardown(self) {
        print("Tearing down infrastructure...")
        
        if self.volume != "" {
            self.client.remove_volume(self.volume)
        }
        
        if self.network != "" {
            self.client.remove_network(self.network)
        }
        
        return true
    }
}

// ----------------------------------------------------------------------------
// Health Checker
// ----------------------------------------------------------------------------
instance HealthChecker {
    DockerClient client

    HealthChecker new() {
        self.client = DockerClient.new()
    }

    // Wait for container to be healthy
    bool wait_healthy(self, str container_id, int timeout) {
        print("Waiting for " + container_id + " to be healthy...")
        
        elapsed = 0
        interval = 2
        
        while elapsed < timeout {
            // Check container status
            status = self.client.inspect_container(container_id)
            
            if status != "" {
                print("  Container is running")
                return true
            }
            
            print("  Waiting... (" + format_int(elapsed) + "s)")
            os.sleep_secs(interval)
            elapsed = elapsed + interval
        }
        
        print("  Timeout!")
        return false
    }

    // Check all containers
    bool check_all(self, str[] containers, int timeout) {
        len = containers.len()
        for i in 0..len {
            if !self.wait_healthy(containers[i], timeout) {
                return false
            }
        }
        return true
    }
}

// ----------------------------------------------------------------------------
// Service Registry - Track deployed services
// ----------------------------------------------------------------------------
instance ServiceRegistry {
    str[] service_names
    str[] service_ids

    ServiceRegistry new() {
        self.service_names = []
        self.service_ids = []
    }

    void register(self, str name, str id) {
        self.service_names.push(name)
        self.service_ids.push(id)
        print("Registered: " + name + " -> " + id)
    }

    str get_id(self, str name) {
        len = self.service_names.len()
        for i in 0..len {
            if self.service_names[i] == name {
                return self.service_ids[i]
            }
        }
        return ""
    }

    void list(self) {
        print("=== Deployed Services ===")
        len = self.service_names.len()
        for i in 0..len {
            print("  " + self.service_names[i] + ": " + self.service_ids[i])
        }
    }

    void clear(self) {
        self.service_names = []
        self.service_ids = []
    }
}
