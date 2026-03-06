module app.server

str status_line(str host, int port, bool verbose) {
    if verbose {
        return "native server ready at {host}:{port}"
    }
    return "server ready"
}
