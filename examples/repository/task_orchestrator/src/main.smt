module main

import app.service
import app.report

args {
    str mode = "serve"
    int workers = 4
    str queue = "critical"
    bool verbose = true
}

int main() {
    result = app.service.run(args.mode, args.workers, args.queue, args.verbose)
    print(app.report.summary(args.mode, args.workers, args.queue, result))
    return result
}
