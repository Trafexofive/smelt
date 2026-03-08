module app.report

str summary(str mode, int workers, str queue_name, int code) {
    status = "ok"
    if code != 0 {
        status = "error"
    }
    return "task_orchestrator mode={mode} workers={workers} queue={queue_name} status={status}"
}
