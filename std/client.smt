module client

import shell

int get(str url, bool body = false) {
    if body {
        return shell.exec("curl -fsS " + url)
    }
    return shell.exec("curl -fsS -o /dev/null " + url)
}
