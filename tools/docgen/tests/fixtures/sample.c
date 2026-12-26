/* A small modern C translation unit. */
static int add(int a, int b)
{
    return a + b;
}

int call_add(void)
{
    int (*operation)(int, int) = add;
    const char *text = "not_a_call(99); /* still a string */";
    /* add(100, 200); is not an executable call. */
    return operation(1, 2) + add(3, 4) + (text[0] == 'x');
}
