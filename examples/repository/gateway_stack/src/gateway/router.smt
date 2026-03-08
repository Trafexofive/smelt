module gateway.router

import contracts.message

Response route(Request req) {
    if req.path == "/health" {
        return Response.new(200, "ok")
    }
    if req.path == "/metrics" {
        return Response.new(200, "requests_total 1")
    }
    return Response.new(404, "not-found")
}
