# Smelt Standard Library

Maximum QOL standard library for Smelt. Go ain't got shit on this.

## Modules

### Core Modules

| Module | Description | Status |
|--------|-------------|--------|
| `io` | Basic I/O (`print`) | ✅ |
| `string` | String manipulation | ✅ |
| `math` | Math utilities, vectors, random | ✅ |
| `os` | OS utilities | ✅ |
| `shell` | Shell command execution | ✅ |

### Data Structures

| Module | Description | Status |
|--------|-------------|--------|
| `array` | Dynamic arrays | 🚧 |
| `channel` | Thread-safe channels | ✅ |
| `thread` | POSIX threads | ✅ |

### Networking

| Module | Description | Status |
|--------|-------------|--------|
| `http` | HTTP server/client | ✅ |
| `net` | TCP sockets | ✅ |
| `client` | HTTP client helpers | ✅ |

### UI/Graphics

| Module | Description | Status |
|--------|-------------|--------|
| `ncurses` | Terminal UI (auto-bound) | ✅ |
| `raylib` | Game development (auto-bound) | ✅ |
| `tui` | High-level TUI widgets | 🚧 |

### Configuration

| Module | Description | Status |
|--------|-------------|--------|
| `yaml` | YAML parsing/generation | ✅ |

---

## Module Details

### math

Complete math library with vectors, matrices, random numbers, and statistics.

```smelt
import math

// Constants
print(math.PI)        // 3.14159265358979...
print(math.E)         // 2.71828182845904...
print(math.PHI)       // 1.61803398874989... (golden ratio)

// Basic functions
math.sin(math.PI / 2)     // 1.0
math.cos(0)               // 1.0
math.sqrt(16)             // 4.0
math.pow(2, 10)           // 1024.0
math.log(math.E)          // 1.0
math.abs(-42)             // 42

// Vector2
v1 = math.Vec2.new(3.0, 4.0)
v2 = math.Vec2.new(1.0, 2.0)

print(v1.length())        // 5.0
print(v1.dot(v2))         // 11.0

v3 = v1 + v2              // Vec2(4.0, 6.0)
v4 = v1 * 2.0             // Vec2(6.0, 8.0)
v5 = v1.normalize()       // Unit vector

// Vector3
v = math.Vec3.new(1.0, 2.0, 3.0)
print(v.length())         // 3.741...
print(v.cross(math.Vec3.new(0, 0, 1)))

// Matrix3 (2D transforms)
m = math.Mat3.identity()
m = math.Mat3.translation(10.0, 20.0)
m = math.Mat3.rotation(math.PI / 4)  // 45 degrees
m = math.Mat3.scale(2.0, 2.0)

transformed = m.transform(v1)

// Random numbers
rng = math.Random.new(42)  // Seeded RNG

i = rng.range(1, 100)      // Random int [1, 100]
f = rng.float()            // Random float [0, 1)
b = rng.bool()             // Random boolean

// Global convenience functions
math.rand()                // Random int
math.rand_range(1, 6)      // Dice roll
math.randf()               // Random float
math.randf_range(0.0, 1.0)

// Statistics
values = [1.0, 2.0, 3.0, 4.0, 5.0]
math.mean(values)          // 3.0
math.variance(values)      // 2.0
math.stddev(values)        // 1.414...

// Interpolation
math.lerp(0.0, 100.0, 0.5)     // 50.0
math.smoothstep(0.0, 1.0, 0.5) // 0.5
math.ease_in_quad(0.5)         // 0.25

// Angle conversions
rad = math.deg_to_rad(180.0)   // PI
deg = math.rad_to_deg(math.PI) // 180.0
```

### yaml

YAML parsing and generation.

```smelt
import yaml

// Parse YAML string
doc = yaml.parse("name: Alice\nage: 30\nactive: true")

// Access values
name = yaml.yaml_as_string(yaml.yaml_get(doc, "name"))
age = yaml.yaml_as_int(yaml.yaml_get(doc, "age"))
active = yaml.yaml_as_bool(yaml.yaml_get(doc, "active"))

// Create YAML
person = yaml.yaml_object(
    ["name", "age", "active"],
    [yaml.yaml_string("Bob"), yaml.yaml_int(25), yaml.yaml_bool(true)]
)

// Emit to string
output = yaml.emit(person)
```

### string

String manipulation utilities.

```smelt
import string

// Basic operations
string.len("hello")           // 5
string.contains("hello", "ell")  // true
string.eq("abc", "abc")       // true

// Transformation
string.upper("hello")         // "HELLO"
string.lower("WORLD")         // "world"
string.trim("  hello  ")      // "hello"

// Substring
string.substr("hello", 1, 3)  // "ell"
string.left("hello", 2)       // "he"
string.right("hello", 2)      // "lo"

// Padding
string.pad_left("42", 5, "0")    // "00042"
string.pad_right("Hi", 5, ".")   // "Hi..."
string.center("X", 7, "-")       // "---X---"

// Repetition
string.repeat("ab", 3)       // "ababab"

// Formatting
string.format_int(42)        // "42"
string.format_float(3.14159, 2)  // "3.14"

// Parsing
string.parse_int("42")       // 42
string.parse_float("3.14")   // 3.14
```

### docker (TODO)

Docker Engine API client.

```smelt
import docker

client = docker.DockerClient.new()

// Check connectivity
if client.ping() {
    print("Docker daemon connected")
}

// List containers
containers = client.list_containers(true)

// Create and start container
config = docker.ContainerConfig.new("nginx:latest")
config = config.with_name("web")
config = config.with_port("8080:80")

id = client.create_container(config)
client.start_container(id)

// Get logs
logs = client.logs(id)

// Cleanup
client.stop_container(id)
client.remove_container(id, true)

// Builder pattern
id = docker.ContainerBuilder.new("redis")
    .name("cache")
    .port("6379:6379")
    .volume("/data:/data")
    .auto_remove()
    .start()
```

### microservice (TODO)

Microservice patterns: service discovery, circuit breakers, rate limiting.

```smelt
import microservice

// Service registry
registry = microservice.ServiceRegistry.new()

instance = microservice.ServiceInstance.new("api", "localhost", 8080)
registry.register(instance)

// Get healthy instance
inst = registry.next_instance("api")

// Circuit breaker
cb = microservice.CircuitBreaker.new("database")

result = cb.call(fn() {
    return database.query("SELECT 1")
})

// Rate limiter
limiter = microservice.RateLimiter.new(100, 10.0)  // 100 tokens, 10/sec

if limiter.acquire() {
    // Process request
} else {
    // Rate limited
}

// Retry with backoff
config = microservice.RetryConfig.new()
    .with_max_retries(3)
    .with_base_delay(100)

result = microservice.retry(fn() {
    return flaky_operation()
}, config)

// Service builder
service = microservice.ServiceBuilder.new("my-service")
    .port(8080)
    .with_circuit_breaker(5, 30)
    .with_rate_limit(100, 10.0)
    .enable_logging()
    .enable_metrics()

service.start()
```

---

## Auto-Binding

Generate bindings for any C library:

```bash
# Generate ncurses bindings
./build/smelt bind /usr/include/ncurses.h -o std/ncurses.smt

# Generate raylib bindings  
./build/smelt bind /usr/include/raylib.h -o std/raylib.smt

# Generate curl bindings
./build/smelt bind /usr/include/curl/curl.h -o std/curl.smt

# Generate zlib bindings
./build/smelt bind /usr/include/zlib.h -o std/zlib.smt
```

---

## Contributing

1. Keep it simple and composable
2. Prefer functions over methods when possible
3. Document with examples
4. No bitwise operators (not yet supported)
5. No `for x in collection` (use index-based loops)

---

## Roadmap

- [ ] Complete docker module
- [ ] Complete microservice module  
- [ ] JSON module
- [ ] UUID module
- [ ] Cryptography module
- [ ] Database drivers (postgres, mysql, sqlite)
- [ ] Message queue (redis, rabbitmq)
- [ ] Full TUI widget library
