#include "statevector.h"

#include <math.h>
#include <stdio.h>

static int failures = 0;

#define CHECK(cond)                                                 \
    do {                                                            \
        if (!(cond)) {                                              \
            printf("  ECHEC ligne %d : %s\n", __LINE__, #cond);     \
            failures++;                                             \
        }                                                           \
    } while (0)

static int approx(double a, double b)
{
    return fabs(a - b) < 1e-12;
}

/* Vérifie que l'état vaut exactement |index⟩ : amplitude 1 à `index`, 0 partout ailleurs */
static int is_basis_state(const statevector *sv, size_t index)
{
    for (size_t i = 0; i < sv_size(sv); i++) {
        cplx a;
        if (sv_amplitude(sv, i, &a) != SV_OK)
            return 0;
        double expected = (i == index) ? 1.0 : 0.0;
        if (!approx(creal(a), expected) || !approx(cimag(a), 0.0))
            return 0;
    }
    return 1;
}

/* Debug : affiche les amplitudes non nulles sous la forme |bits⟩ (q0 à droite) */
static void print_state(const char *label, const statevector *sv)
{
    int n = sv_num_qubits(sv);
    printf("  [%s]\n", label);
    for (size_t i = 0; i < sv_size(sv); i++) {
        cplx a;
        sv_amplitude(sv, i, &a);
        if (approx(creal(a), 0.0) && approx(cimag(a), 0.0))
            continue;
        printf("    |");
        for (int k = n - 1; k >= 0; k--)
            putchar(((i >> k) & 1) ? '1' : '0');
        printf("⟩ (indice %zu) : %+.4f %+.4fi\n", i, creal(a), cimag(a));
    }
}

/* Vérifie qu'une amplitude vaut (re + im·i) */
static int amp_is(const statevector *sv, size_t index, double re, double im)
{
    cplx a;
    if (sv_amplitude(sv, index, &a) != SV_OK)
        return 0;
    return approx(creal(a), re) && approx(cimag(a), im);
}

static void test_x(void)
{
    printf("test_x\n");
    statevector *sv = NULL;

    /* 1 qubit : X|0⟩ = |1⟩ */
    CHECK(sv_create(1, &sv) == SV_OK);
    print_state("1 qubit, initial", sv);
    CHECK(sv_x(sv, 0) == SV_OK);
    print_state("apres X(q0)", sv);
    CHECK(is_basis_state(sv, 1));
    sv_destroy(sv);

    /* 3 qubits : X sur q1 -> |010⟩ = indice 2 (vérifie le stride) */
    CHECK(sv_create(3, &sv) == SV_OK);
    print_state("3 qubits, initial", sv);
    CHECK(sv_x(sv, 1) == SV_OK);
    print_state("apres X(q1)", sv);
    CHECK(is_basis_state(sv, 2));

    /* X sur q2 en plus -> |110⟩ = indice 6 */
    CHECK(sv_x(sv, 2) == SV_OK);
    print_state("apres X(q2)", sv);
    CHECK(is_basis_state(sv, 6));

    /* X est sa propre inverse : X·X = I */
    CHECK(sv_x(sv, 2) == SV_OK);
    CHECK(sv_x(sv, 1) == SV_OK);
    print_state("apres X(q2) puis X(q1) -> retour", sv);
    CHECK(is_basis_state(sv, 0));

    /* Erreurs */
    CHECK(sv_x(sv, -1) == SV_ERR_INVALID_QUBIT);
    CHECK(sv_x(sv, 3) == SV_ERR_INVALID_QUBIT);
    CHECK(sv_x(NULL, 0) == SV_ERR_INVALID_ARG);
    print_state("apres les appels en erreur", sv);
    CHECK(is_basis_state(sv, 0)); /* un appel en erreur ne modifie pas l'état */
    sv_destroy(sv);
}

static void test_z(void)
{
    printf("test_z\n");
    statevector *sv = NULL;

    /* Z|0⟩ = |0⟩ : rien ne change */
    CHECK(sv_create(1, &sv) == SV_OK);
    CHECK(sv_z(sv, 0) == SV_OK);
    print_state("Z|0>", sv);
    CHECK(is_basis_state(sv, 0));

    /* Z|1⟩ = -|1⟩ : seul le signe change */
    CHECK(sv_x(sv, 0) == SV_OK);
    CHECK(sv_z(sv, 0) == SV_OK);
    print_state("Z|1>", sv);
    CHECK(amp_is(sv, 0, 0.0, 0.0));
    CHECK(amp_is(sv, 1, -1.0, 0.0));

    /* Z·Z = I */
    CHECK(sv_z(sv, 0) == SV_OK);
    print_state("Z·Z|1>", sv);
    CHECK(is_basis_state(sv, 1));
    sv_destroy(sv);

    /* 3 qubits : Z sur q1 de |010⟩ -> -|010⟩, Z sur q0 (qui vaut 0) -> inchangé */
    CHECK(sv_create(3, &sv) == SV_OK);
    CHECK(sv_x(sv, 1) == SV_OK);
    CHECK(sv_z(sv, 0) == SV_OK);
    print_state("Z(q0) sur |010>", sv);
    CHECK(is_basis_state(sv, 2));
    CHECK(sv_z(sv, 1) == SV_OK);
    print_state("Z(q1) sur |010>", sv);
    CHECK(amp_is(sv, 2, -1.0, 0.0));

    /* Erreurs */
    CHECK(sv_z(sv, -1) == SV_ERR_INVALID_QUBIT);
    CHECK(sv_z(sv, 3) == SV_ERR_INVALID_QUBIT);
    CHECK(sv_z(NULL, 0) == SV_ERR_INVALID_ARG);
    sv_destroy(sv);
}

static void test_h(void)
{
    printf("test_h\n");
    const double s = 1.0 / sqrt(2.0);
    statevector *sv = NULL;

    /* H|0⟩ = (|0⟩ + |1⟩)/√2 */
    CHECK(sv_create(1, &sv) == SV_OK);
    CHECK(sv_h(sv, 0) == SV_OK);
    print_state("H|0>", sv);
    CHECK(amp_is(sv, 0, s, 0.0));
    CHECK(amp_is(sv, 1, s, 0.0));

    /* H·H = I (interférence : on revient à |0⟩) */
    CHECK(sv_h(sv, 0) == SV_OK);
    print_state("H·H|0>", sv);
    CHECK(is_basis_state(sv, 0));

    /* H|1⟩ = (|0⟩ - |1⟩)/√2 */
    CHECK(sv_x(sv, 0) == SV_OK);
    CHECK(sv_h(sv, 0) == SV_OK);
    print_state("H|1>", sv);
    CHECK(amp_is(sv, 0, s, 0.0));
    CHECK(amp_is(sv, 1, -s, 0.0));
    sv_destroy(sv);

    /* H·Z·H = X : H Z H |0⟩ = |1⟩ */
    CHECK(sv_create(1, &sv) == SV_OK);
    CHECK(sv_h(sv, 0) == SV_OK);
    CHECK(sv_z(sv, 0) == SV_OK);
    CHECK(sv_h(sv, 0) == SV_OK);
    print_state("H·Z·H|0>", sv);
    CHECK(is_basis_state(sv, 1));
    sv_destroy(sv);

    /* 2 qubits : H sur les deux -> superposition uniforme, 1/2 partout */
    CHECK(sv_create(2, &sv) == SV_OK);
    CHECK(sv_h(sv, 0) == SV_OK);
    CHECK(sv_h(sv, 1) == SV_OK);
    print_state("H(q0) H(q1)|00>", sv);
    for (size_t i = 0; i < 4; i++)
        CHECK(amp_is(sv, i, 0.5, 0.0));

    /* Erreurs */
    CHECK(sv_h(sv, -1) == SV_ERR_INVALID_QUBIT);
    CHECK(sv_h(sv, 2) == SV_ERR_INVALID_QUBIT);
    CHECK(sv_h(NULL, 0) == SV_ERR_INVALID_ARG);
    sv_destroy(sv);
}

int main(void)
{
    test_x();
    test_z();
    test_h();

    if (failures == 0) {
        printf("\ngate ok\n");
        return 0;
    }
    printf("\n%d echec(s)\n", failures);
    return 1;
}
