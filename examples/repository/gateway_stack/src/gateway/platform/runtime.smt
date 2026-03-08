module platform.runtime

import http
import client
import thread
import channel

int boot_edge(str host, int port, bool verbose = true) {
    fd = http.listen(port)
    if verbose {
        print("edge listening host={host} port={port} fd={fd}")
    }
    return 0
}

int boot_worker(bool verbose = true) {
    ch = channel.new(16)
    if verbose {
        print("worker channel ready")
    }
    channel.send(ch, 1)
    n = channel.recv(ch)
    if verbose {
        print("worker consumed job={n}")
    }
    channel.close(ch)
    channel.free(ch)
    return 0
}

int ping_upstream(str host, int port, bool verbose = true) {
    url = "http://" + host + ":" + port + "/health"
    code = client.get(url, false)
    if verbose {
        print("upstream ping code={code}")
    }
    return code
}
