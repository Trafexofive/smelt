module app.scheduler

import queue

instance Scheduler {
    int workers

    Scheduler new(int workers) {
        self.workers = workers
    }

    int tick(self, Queue q, bool verbose = true) {
        if verbose {
            print("scheduler workers={self.workers} queued={q.len()}")
        }
        if q.len() == 0 {
            return 1
        }
        return 0
    }
}
