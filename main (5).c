#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAXN 15
#define MAXK 105

typedef struct {
    char color[MAXN][MAXN];
} Face;

int N, K;
Face initial[6];
char instructions[MAXK][120];

// Helper — check if a face is solved
int all_same(Face *f) {
    char first = f->color[0][0];
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            if (f->color[i][j] != first)
                return 0;
    return 1;
}

// Helper — check if any face is solved
int any_face_solved(Face c[6]) {
    for (int i = 0; i < 6; i++)
        if (all_same(&c[i]))
            return 1;
    return 0;
}

// Rotate a face 90° CW ("right") or CCW ("left")
void rotate_face(Face *f, const char *dir) {
    Face tmp;
    if (strcmp(dir, "right") == 0) {
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++)
                tmp.color[i][j] = f->color[N - j - 1][i];
    } else {
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++)
                tmp.color[i][j] = f->color[j][N - i - 1];
    }
    *f = tmp;
}

// Copy cube
void copy_cube(Face dest[6], Face src[6]) {
    for (int i = 0; i < 6; i++)
        dest[i] = src[i];
}

// Apply instruction (simplified symbolic model)
void apply_instruction(Face c[6], const char *inst) {
    Face tmp[6];
    copy_cube(tmp, c);

    if (strcmp(inst, "turn left") == 0) {
        // front->left->back->right->front
        c[3] = tmp[5];
        c[4] = tmp[3];
        c[1] = tmp[4];
        c[5] = tmp[1];
        // top and base remain but rotate
        c[2] = tmp[2];
        c[0] = tmp[0];
        rotate_face(&c[2], "right");
        rotate_face(&c[0], "left");
    }
    else if (strcmp(inst, "turn right") == 0) {
        c[3] = tmp[4];
        c[5] = tmp[3];
        c[1] = tmp[5];
        c[4] = tmp[1];
        c[2] = tmp[2];
        c[0] = tmp[0];
        rotate_face(&c[2], "left");
        rotate_face(&c[0], "right");
    }
    else if (strcmp(inst, "rotate front") == 0) {
        // front -> base -> back -> top -> front (cyclic)
        c[3] = tmp[2];
        c[0] = tmp[3];
        c[1] = tmp[0];
        c[2] = tmp[1];
        c[4] = tmp[4];
        c[5] = tmp[5];
        rotate_face(&c[4], "right");
        rotate_face(&c[5], "left");
    }
    else if (strcmp(inst, "rotate back") == 0) {
        c[3] = tmp[0];
        c[2] = tmp[3];
        c[1] = tmp[2];
        c[0] = tmp[1];
        c[4] = tmp[4];
        c[5] = tmp[5];
        rotate_face(&c[4], "left");
        rotate_face(&c[5], "right");
    }
    else if (strcmp(inst, "rotate left") == 0) {
        c[2] = tmp[5];
        c[4] = tmp[2];
        c[0] = tmp[4];
        c[5] = tmp[0];
        c[3] = tmp[3];
        c[1] = tmp[1];
        rotate_face(&c[3], "left");
        rotate_face(&c[1], "right");
    }
    else if (strcmp(inst, "rotate right") == 0) {
        c[2] = tmp[4];
        c[5] = tmp[2];
        c[0] = tmp[5];
        c[4] = tmp[0];
        c[3] = tmp[3];
        c[1] = tmp[1];
        rotate_face(&c[3], "right");
        rotate_face(&c[1], "left");
    }
    else {
        // side index direction -> simplified: rotate that face left/right
        char side[16], dir[16];
        int idx;
        if (sscanf(inst, "%15s %d %15s", side, &idx, dir) == 3) {
            int map = -1;
            if (strcmp(side, "base") == 0) map = 0;
            else if (strcmp(side, "back") == 0) map = 1;
            else if (strcmp(side, "top") == 0) map = 2;
            else if (strcmp(side, "front") == 0) map = 3;
            else if (strcmp(side, "left") == 0) map = 4;
            else if (strcmp(side, "right") == 0) map = 5;
            if (map != -1) {
                if (strcmp(dir, "left") == 0 || strcmp(dir, "up") == 0)
                    rotate_face(&c[map], "left");
                else
                    rotate_face(&c[map], "right");
            }
        }
    }
}

// Try removing one instruction to see if solved
int check_remove_instruction(int remove_index) {
    Face tmp[6];
    copy_cube(tmp, initial);

    for (int i = 0; i < K; i++) {
        if (i == remove_index) continue;
        apply_instruction(tmp, instructions[i]);
    }
    return any_face_solved(tmp);
}

// Try faulty cube correction
int try_faulty_cube(int *out_rem) {
    for (int f = 0; f < 6; f++) {
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) {
                char orig = initial[f].color[i][j];
                for (char newC = 'A'; newC <= 'Z'; newC++) {
                    if (newC == orig) continue;
                    Face mod[6];
                    copy_cube(mod, initial);
                    mod[f].color[i][j] = newC;

                    for (int rem = 0; rem < K; rem++) {
                        Face tmp[6];
                        copy_cube(tmp, mod);
                        for (int k = 0; k < K; k++) {
                            if (k == rem) continue;
                            apply_instruction(tmp, instructions[k]);
                        }
                        if (any_face_solved(tmp)) {
                            *out_rem = rem;
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

int main() {
    if (scanf("%d %d", &N, &K) != 2) return 0;

    // Read 6 faces, each N lines with N space-separated characters
    for (int f = 0; f < 6; f++) {
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) {
                // read one non-space character
                do {
                    if (scanf(" %c", &initial[f].color[i][j]) != 1) return 0;
                } while (initial[f].color[i][j] == ' ' || initial[f].color[i][j] == '\n' );
            }
        }
    }

    // Read K instruction lines
    getchar(); // consume endline after last char read
    for (int i = 0; i < K; i++) {
        if (!fgets(instructions[i], sizeof(instructions[i]), stdin)) instructions[i][0] = '\0';
        // trim newline
        size_t L = strlen(instructions[i]);
        while (L > 0 && (instructions[i][L-1] == '\n' || instructions[i][L-1] == '\r')) {
            instructions[i][--L] = '\0';
        }
    }

    // 1) Try non-faulty case
    for (int rem = 0; rem < K; rem++) {
        if (check_remove_instruction(rem)) {
            printf("%s\n", instructions[rem]);
            return 0;
        }
    }

    // 2) Try faulty cube
    int rem_idx;
    if (try_faulty_cube(&rem_idx)) {
        printf("Faulty\n%s\n", instructions[rem_idx]);
        return 0;
    }

    // 3) Not possible
    printf("Not Possible\n");
    return 0;
}
