module app.task

instance Task {
    str name
    int retries

    Task new(str name, int retries = 0) {
        self.name = name
        self.retries = retries
    }
}
