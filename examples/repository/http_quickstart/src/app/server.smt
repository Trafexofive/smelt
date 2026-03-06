module app.server

str banner(str host, int port, bool verbose) {
    if verbose {
        return "http_quickstart verbose"
    }
    return "http_quickstart"
}
