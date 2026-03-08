module app.service

import task
import queue
import scheduler

int run(str mode, int workers, str queue_name, bool verbose = true) {
    q = Queue.new(queue_name)
    sched = Scheduler.new(workers)

    q.push(Task.new("email-digest", 3))
    q.push(Task.new("billing-rollup", 1))

    if mode == "dry-run" {
        if verbose {
            print("dry-run queue={queue_name} workers={workers} queued={q.len()}")
        }
        return 0
    }

    return sched.tick(q, verbose)
}
