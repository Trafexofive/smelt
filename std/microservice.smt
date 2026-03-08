module microservice

// ============================================================================
// Smelt Standard Library - Microservice Module
// Circuit breakers, rate limiting, logging, metrics
// ============================================================================

import os

// ----------------------------------------------------------------------------
// Circuit Breaker
// ----------------------------------------------------------------------------
instance CircuitBreaker {
    str name
    str state
    int fail_threshold
    int success_threshold
    int timeout_seconds
    int fail_count
    int success_count
    int last_fail_time
    int last_state_change

    CircuitBreaker new(str n) {
        self.name = n
        self.state = "closed"
        self.fail_threshold = 5
        self.success_threshold = 2
        self.timeout_seconds = 30
        self.fail_count = 0
        self.success_count = 0
        self.last_fail_time = 0
        self.last_state_change = 0
    }

    bool can_execute(self) {
        if self.state == "closed" {
            return true
        }
        
        if self.state == "open" {
            now = os.timestamp()
            elapsed = now - self.last_state_change
            if elapsed >= self.timeout_seconds {
                self.state = "half-open"
                self.last_state_change = now
                return true
            }
            return false
        }
        
        return true
    }

    void on_success(self) {
        if self.state == "half-open" {
            self.success_count = self.success_count + 1
            if self.success_count >= self.success_threshold {
                self.state = "closed"
                self.fail_count = 0
                self.success_count = 0
                self.last_state_change = os.timestamp()
            }
        } else if self.state == "closed" {
            self.fail_count = 0
        }
    }

    void on_failure(self) {
        self.fail_count = self.fail_count + 1
        self.last_fail_time = os.timestamp()
        
        if self.state == "half-open" {
            self.state = "open"
            self.last_state_change = os.timestamp()
        } else if self.state == "closed" {
            if self.fail_count >= self.fail_threshold {
                self.state = "open"
                self.last_state_change = os.timestamp()
            }
        }
    }

    str get_state(self) {
        return self.state
    }

    int get_fail_count(self) {
        return self.fail_count
    }
}

// ----------------------------------------------------------------------------
// Rate Limiter (Token Bucket)
// ----------------------------------------------------------------------------
instance RateLimiter {
    int capacity
    int tokens
    int refill_rate
    int last_refill

    RateLimiter new(int cap, int rate) {
        self.capacity = cap
        self.tokens = cap
        self.refill_rate = rate
        self.last_refill = 0
    }

    bool acquire(self, int tokens) {
        self.refill()
        
        if self.tokens >= tokens {
            self.tokens = self.tokens - tokens
            return true
        }
        return false
    }

    void refill(self) {
        now = os.timestamp()
        if self.last_refill == 0 {
            self.last_refill = now
            return
        }
        
        elapsed = now - self.last_refill
        tokens_to_add = elapsed * self.refill_rate
        if self.tokens + tokens_to_add > self.capacity {
            self.tokens = self.capacity
        } else {
            self.tokens = self.tokens + tokens_to_add
        }
        self.last_refill = now
    }

    int available_tokens(self) {
        self.refill()
        return self.tokens
    }
}

// ----------------------------------------------------------------------------
// Retry Config
// ----------------------------------------------------------------------------
instance RetryConfig {
    int max_retries
    int base_delay_ms
    int max_delay_ms

    RetryConfig new() {
        self.max_retries = 3
        self.base_delay_ms = 100
        self.max_delay_ms = 10000
    }

    RetryConfig with_max_retries(self, int n) {
        self.max_retries = n
        return self
    }

    RetryConfig with_base_delay(self, int ms) {
        self.base_delay_ms = ms
        return self
    }

    RetryConfig with_max_delay(self, int ms) {
        self.max_delay_ms = ms
        return self
    }
}

// ----------------------------------------------------------------------------
// Request Logger
// ----------------------------------------------------------------------------
instance RequestLogger {
    str service_name
    bool log_headers
    bool log_body
    int max_body_size

    RequestLogger new(str name) {
        self.service_name = name
        self.log_headers = true
        self.log_body = false
        self.max_body_size = 1024
    }

    void log_request(self, str method, str path) {
        timestamp = os.timestamp()
        print("[" + format_int(timestamp) + "] " + self.service_name + " <- " + method + " " + path)
    }

    void log_response(self, int status, int duration_ms) {
        timestamp = os.timestamp()
        print("[" + format_int(timestamp) + "] " + self.service_name + " -> " + format_int(status) + " (" + format_int(duration_ms) + "ms)")
    }
}

// ----------------------------------------------------------------------------
// Metrics Collector
// ----------------------------------------------------------------------------
instance MetricsCollector {
    str service_name
    str[] counter_names
    int[] counter_values

    MetricsCollector new(str name) {
        self.service_name = name
    }

    void increment(self, str name, int value) {
        idx = self.find_counter(name)
        if idx < 0 {
            self.counter_names.push(name)
            self.counter_values.push(value)
        } else {
            0 = 0 + value
        }
    }

    int get_counter(self, str name) {
        idx = self.find_counter(name)
        if idx < 0 {
            return 0
        }
        return 0
    }

    int find_counter(self, str name) {
        len = self.counter_names.len()
        for i in 0..len {
            if self.counter_names[i] == name {
                return i
            }
        }
        return -1
    }

    str export_prometheus(self) {
        output = ""
        len = self.counter_names.len()
        for i in 0..len {
            output = output + self.service_name + "_" + self.counter_names[i] + " " + format_int(self.counter_values[i]) + "\n"
        }
        return output
    }
}

// ----------------------------------------------------------------------------
// Distributed Lock
// ----------------------------------------------------------------------------
instance DistributedLock {
    str name
    str owner_id
    int ttl_seconds
    int acquired_at

    DistributedLock new(str n, int ttl) {
        self.name = n
        self.owner_id = ""
        self.ttl_seconds = ttl
        self.acquired_at = 0
    }

    bool acquire(self, str owner_id) {
        self.owner_id = owner_id
        self.acquired_at = os.timestamp()
        return true
    }

    bool release(self, str owner_id) {
        if self.owner_id == owner_id {
            self.owner_id = ""
            self.acquired_at = 0
            return true
        }
        return false
    }

    bool is_locked(self) {
        if self.acquired_at == 0 {
            return false
        }
        now = os.timestamp()
        elapsed = now - self.acquired_at
        return elapsed < self.ttl_seconds
    }
}

// ----------------------------------------------------------------------------
// Shutdown Handler
// ----------------------------------------------------------------------------
instance ShutdownHandler {
    int timeout_seconds
    bool shutting_down

    ShutdownHandler new() {
        self.timeout_seconds = 30
        self.shutting_down = false
    }

    void initiate_shutdown(self) {
        self.shutting_down = true
        os.sleep_secs(self.timeout_seconds)
    }

    bool is_shutting_down(self) {
        return self.shutting_down
    }
}

// ----------------------------------------------------------------------------
// Service Builder
// ----------------------------------------------------------------------------
instance ServiceBuilder {
    str name
    str host
    int port
    CircuitBreaker circuit_breaker
    RateLimiter rate_limiter
    RequestLogger logger
    MetricsCollector metrics
    ShutdownHandler shutdown

    ServiceBuilder new(str n) {
        self.name = n
        self.host = "0.0.0.0"
        self.port = 8080
        self.circuit_breaker = CircuitBreaker.new(n)
        self.rate_limiter = RateLimiter.new(100, 10)
        self.logger = RequestLogger.new(n)
        self.metrics = MetricsCollector.new(n)
        self.shutdown = ShutdownHandler.new()
    }

    ServiceBuilder port(self, int p) {
        self.port = p
        return self
    }

    ServiceBuilder host(self, str h) {
        self.host = h
        return self
    }

    ServiceBuilder with_circuit_breaker(self, int threshold, int timeout) {
        self.circuit_breaker.fail_threshold = threshold
        self.circuit_breaker.timeout_seconds = timeout
        return self
    }

    ServiceBuilder with_rate_limit(self, int capacity, int rate) {
        self.rate_limiter = RateLimiter.new(capacity, rate)
        return self
    }

    ServiceBuilder enable_logging(self) {
        self.logger.log_body = true
        return self
    }

    ServiceBuilder enable_metrics(self) {
        return self
    }

    void start(self) {
        print("Starting service " + self.name + " on " + self.host + ":" + format_int(self.port))
    }

    void stop(self) {
        self.shutdown.initiate_shutdown()
        print("Service " + self.name + " stopped")
    }
}
