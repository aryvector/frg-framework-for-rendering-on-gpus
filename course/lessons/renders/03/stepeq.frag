#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
// Going deeper's three spellings, compared at values around 0.5 and at 0.5 exactly: green if all agree, red if not.
void main()
{
    float zero = min(v_uv.x, 0.0);   // 0 here (v_uv.x is never below 0), known only at run time: nothing is folded
    float values[7] = float[](0.0, 0.25, 0.4999, 0.5, 0.5001, 0.75, 1.0);
    bool agree = true;
    for (int i = 0; i < 7; ++i)
    {
        float u = values[i] + zero;
        float a;
        if (u >= 0.5) a = 1.0; else a = 0.0;
        float b = (u >= 0.5) ? 1.0 : 0.0;
        float c = step(0.5, u);
        agree = agree && a == b && b == c;
    }
    out_color = agree ? vec4(0.0, 1.0, 0.0, 1.0) : vec4(1.0, 0.0, 0.0, 1.0);
}
