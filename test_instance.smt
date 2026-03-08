
instance Vec2 {
    int x
    int y

    int len(Vec2 self) {
        return self.x * self.x + self.y * self.y
    }
}

Vec2 v
v.x = 3
v.y = 4
int l = v.len()
print(l)
