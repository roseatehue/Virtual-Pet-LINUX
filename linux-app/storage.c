int storage_save(const Pet *p) {
    int r = save_atomic(p);
    if (r != 0) perror("storage_save");
    return r;
}

