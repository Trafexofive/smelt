module gateway.middleware

import contracts.message

Request with_defaults(Request req) {
    if req.method == "" {
        return Request.new("GET", req.path)
    }
    return req
}
