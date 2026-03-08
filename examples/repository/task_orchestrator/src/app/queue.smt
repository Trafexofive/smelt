module app.queue

import task

instance Queue {
    str queue_name
    int queued

    Queue new(str queue_name) {
        self.queue_name = queue_name
        self.queued = 0
    }

    void push(self, Task t) {
        if t.retries >= 0 {
            self.queued++
        }
    }

    int len(self) {
        return self.queued
    }
}
