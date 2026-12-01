
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

void prosm(int size, double **matrix) {
    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++)
            printf("%g ", matrix[i][j]);

        printf("\n");
    }
}

// Метод Гаусса
void gauss(int size, double **matrix, double *opred) {
    *opred = 1;

    for (int i = 0; i < size - 1; i++) {

        if (matrix[i][i] == 0) {
            int flag = 0;

            for (int kef = i + 1; kef < size; kef++) {
                if (matrix[kef][i] != 0) {
                    for (int i2 = 0; i2 < size; i2++) {
                        double peremen = matrix[kef][i2];
                        matrix[kef][i2] = matrix[i][i2];
                        matrix[i][i2] = peremen;
                    }

                    *opred *= -1;
                    flag = 1;
                    break;
                }
            }

            if (flag == 0) {
                *opred = 0;
                return;
            }
        }

        for (int j = i + 1; j < size; j++) {
            double koef = matrix[j][i] / matrix[i][i];

            for (int t = 0; t < size; t++)
                matrix[j][t] -= koef * matrix[i][t];
        }
    }

    for (int i = 0; i < size; i++)
        *opred *= matrix[i][i];
}

int main() {
    int size;

    printf("Введите размер матрицы. (Только квадратные матрицы имеют определитель)\n");
    scanf("%d", &size);

    if (size <= 0) {
        printf("Некорректный размер матрицы!");
        return 1;
    }

    printf("Вводите числа в матрицу:\n");

    double **matrix = (double**)malloc(size * sizeof(double*));
    double opred = 1;

    if (matrix == NULL) {
        printf("Ошибка, память не выделилась!");
        return 1;
    }

    for (int i = 0; i < size; i++) {
        matrix[i] = (double*)malloc(size * sizeof(double));

        if (matrix[i] == NULL) {
            printf("Ошибка, память не выделилась!");

            for (int j = 0; j < i; j++)
                free(matrix[j]);

            free(matrix);
            return 1;
        }
    }

    for (int i = 0; i < size; i++)
        for (int j = 0; j < size; j++)
            scanf("%lf", &matrix[i][j]);

    // Вызов метода Гаусса
    gauss(size, matrix, &opred);

    printf("\nМатрица после метода Гаусса:\n");
    prosm(size, matrix);

    printf("Определитель: %g\n", opred);

    for (int i = 0; i < size; i++)
        free(matrix[i]);

    free(matrix);

    return 0;
}
