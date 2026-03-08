module gateway.service

import contracts.message
import router
import middleware
import platform.runtime

int run(str mode, str host, int port, bool verbose = true) {
    req = Request.new("GET", "/health")
    req = middleware.with_defaults(req)
    res = router.route(req)

    if verbose {
        print("route status={res.code} body={res.body}")
    }

    if mode == "worker" {
        return platform.runtime.boot_worker(verbose)
    }

    code = platform.runtime.boot_edge(host, port, verbose)
    if code != 0 {
        return code
    }
    return platform.runtime.ping_upstream(host, port, verbose)
}
