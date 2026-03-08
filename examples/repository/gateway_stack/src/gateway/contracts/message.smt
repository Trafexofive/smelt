module contracts.message

instance Request {
    str method
    str path

    Request new(str method, str path) {
        self.method = method
        self.path = path
    }
}

instance Response {
    int code
    str body

    Response new(int code, str body) {
        self.code = code
        self.body = body
    }
}
