#include <math.h>
#include <stdio.h>
#include <string.h>

/* Reuse the shipped example verbatim so its CSS remains the regression
   fixture.  No window or GL context is needed for parsing/layout checks. */
#define LUNA_UI_NO_PLATFORM
#define main luna_example_program_main
#include "examples/example.c"
#undef main

int luna_app_run(const LunaAppConfig *cfg) {
    (void)cfg;
    return 0;
}

void luna_app_request_redraw(void) {
}

static int failures;
static int touch_clicks;

static void count_touch_click(LunaElement *element) {
    (void)element;
    touch_clicks++;
}

static void check_true(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        failures++;
    }
}

static void check_near(float actual, float expected, float tolerance,
                       const char *message) {
    if (fabsf(actual - expected) > tolerance) {
        fprintf(stderr, "FAIL: %s (got %.4f, expected %.4f ± %.4f)\n",
                message, actual, expected, tolerance);
        failures++;
    }
}

static LunaElement *find_class(const char *class_name) {
    for (int i = 0; i < elem_count; i++) {
        const char *p = elements[i].class_name;
        size_t wanted = strlen(class_name);
        while (*p) {
            while (*p == ' ') p++;
            const char *end = p;
            while (*end && *end != ' ') end++;
            if ((size_t)(end - p) == wanted && strncmp(p, class_name, wanted) == 0)
                return &elements[i];
            p = end;
        }
    }
    return NULL;
}

static void test_example_layout(void) {
    luna_window_width = 960.0f;
    luna_window_height = 640.0f;
    luna_reset_css();
    luna_parse_html(app_html);
    luna_parse_css(app_css);
    update_layout_pass();

    LunaElement *body = &elements[0];
    LunaElement *card = find_class("card");
    LunaElement *eyebrow = find_class("eyebrow");
    LunaElement *stars_a = find_class("stars-a");
    LunaElement *stars_b = find_class("stars-b");
    LunaElement *stars_c = find_class("stars-c");
    LunaElement *button = NULL;
    LunaElement *arrow = NULL;
    LunaElement *heading = NULL;
    LunaElement *paragraph = NULL;
    LunaElement *before = NULL;

    for (int i = 0; i < elem_count; i++) {
        if (strcmp(elements[i].type, "button") == 0) button = &elements[i];
        if (strcmp(elements[i].type, "span") == 0) arrow = &elements[i];
        if (strcmp(elements[i].type, "h1") == 0) heading = &elements[i];
        if (strcmp(elements[i].type, "p") == 0) paragraph = &elements[i];
        if (elements[i].generated_pseudo == 1) before = &elements[i];
    }

    check_true(card && eyebrow && heading && paragraph && button && arrow && before,
               "all example content and ::before are materialized");
    check_true(stars_a && stars_b && stars_c, "all star fields are present");
    if (!card || !eyebrow || !heading || !paragraph || !button || !arrow || !before ||
        !stars_a || !stars_b || !stars_c) return;

    check_near(body->w, 944.0f, 0.02f, "browser default body margins reduce width");
    check_near(card->w, 490.0f, 0.02f, "card content, padding, and border width");
    check_near(card->h, 266.66f, 0.05f, "card auto height matches collapsed block flow");

    check_near(heading->y - (eyebrow->y + eyebrow->h), 25.46f, 0.05f,
               "adjacent eyebrow/h1 margins collapse to the larger margin");
    check_near(paragraph->y - (heading->y + heading->h), 16.0f, 0.05f,
               "adjacent h1/p margins collapse");

    check_near(button->w, 115.0f, 0.05f, "button shrink-wraps direct text and child span");
    check_near(button->h, 44.0f, 0.05f, "button uses browser small-control line metrics");
    check_true(button->direct_text_before_children, "button preserves direct-text source order");
    check_true(button->has_inline_text_flow && button->inline_text_w > 58.0f,
               "button direct text participates in its inline row");
    check_true(arrow->x >= button->x + button->inline_text_x + button->inline_text_w + 6.9f,
               "span margin follows button text without overlap");

    check_near(before->w, 440.0f, 0.05f, "card ::before resolves left/right insets");
    check_near(before->h, 1.0f, 0.01f, "card ::before keeps its one-pixel height");

    check_true(stars_a->bg_layer_count == 10, "stars-a keeps all 10 backgrounds");
    check_true(stars_b->bg_layer_count == 6, "stars-b keeps all 6 backgrounds");
    check_true(stars_c->bg_layer_count == 4, "stars-c keeps all 4 backgrounds");
    check_true(stars_a->bg_layers[0].grad_rad_r < 0.0f,
               "unsized radial circle resolves as farthest-corner");
    check_true((stars_a->bg_layers[0].grad_stop_px_mask & (1u << 1)) != 0,
               "radial hard-stop pixel length is preserved");
}

static void test_gradient_geometry_and_color(void) {
    const float pi = 3.14159265358979323846f;
    check_near(gradient_stop_basis(GRAD_LINEAR, 0.0f, 0.0f, 1.0f,
                                   0.0f, 0.0f, 0.0f, 960.0f, 640.0f),
               640.0f, 0.01f, "0deg gradient line uses physical height");
    check_near(gradient_stop_basis(GRAD_LINEAR, pi * 0.5f, 1.0f, 0.0f,
                                   0.0f, 0.0f, 0.0f, 960.0f, 640.0f),
               960.0f, 0.01f, "90deg gradient line uses physical width");

    float radial = gradient_stop_basis(GRAD_RADIAL, 0.0f, 0.08f, 0.18f,
                                       -1.0f, 0.0f, 0.0f, 944.0f, 266.66f);
    float far_x = 944.0f * 0.92f;
    float far_y = 266.66f * 0.82f;
    check_near(radial, hypotf(far_x, far_y), 0.02f,
               "off-centre radial gradient reaches its farthest corner");

    float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;
    parse_color("#1238", &r, &g, &b, &a);
    check_near(r, 17.0f / 255.0f, 0.0001f, "#RGBA red nibble expands");
    check_near(g, 34.0f / 255.0f, 0.0001f, "#RGBA green nibble expands");
    check_near(b, 51.0f / 255.0f, 0.0001f, "#RGBA blue nibble expands");
    check_near(a, 136.0f / 255.0f, 0.0001f, "#RGBA alpha nibble expands");
}

static void test_conic_and_ellipse_cascade(void) {
    luna_reset_css();
    luna_parse_html("<body><div id=\"ring\" class=\"ring p0\"></div>"
                    "<div id=\"wash\" class=\"wash\"></div></body>");
    luna_parse_css(":root{--arc:#123fb8;--ring-track:rgba(248,251,255,.8)}"
                   ".ring{background:conic-gradient(from -90deg at 50% 50%,"
                   "rgba(40,103,238,.16) 0%,rgba(40,103,238,.16) 100%)}"
                   ".ring.p95{background:conic-gradient(from -90deg at 50% 50%,"
                   "var(--arc) 0%,var(--arc) 95%,var(--ring-track) 95%,"
                   "var(--ring-track) 100%)}"
                   ".wash{background:radial-gradient(ellipse at 50% 50%,"
                   "#40a8ff 0%,rgba(42,100,236,0) 100%)}");

    int ring = luna_get_element_by_id("ring");
    int wash = luna_get_element_by_id("wash");
    check_true(ring >= 0 && wash >= 0, "gradient fixtures are addressable");
    if (ring < 0 || wash < 0) return;
    check_true(elements[ring].has_gradient &&
               elements[ring].grad_type == GRAD_CONIC,
               "conic-gradient participates in the background cascade");
    check_true(elements[wash].has_gradient &&
               elements[wash].grad_type == GRAD_ELLIPSE,
               "unsized ellipse participates in the background cascade");

    luna_update_classes(ring, "p0", "p95");
    check_true(elements[ring].has_gradient &&
               elements[ring].grad_stop_count == 4,
               "dynamic class restyle replaces the conic gradient");
    check_near(elements[ring].grad_stop_pos[1], 0.95f, 0.001f,
               "dynamic conic restyle keeps its progress hard stop");
    check_near(elements[ring].grad_stop_b[0], 184.0f / 255.0f, 0.001f,
               "dynamic conic restyle updates its arc colour");
}

static void test_declaration_level_important(void) {
    luna_reset_css();
    luna_parse_html("<body><div id=\"cascade\" class=\"mixed\">x</div></body>");
    luna_parse_css(".mixed{color:#f00!important;width:10px}"
                   ".mixed{color:#00f;width:20px}");

    int idx = luna_get_element_by_id("cascade");
    check_true(idx >= 0, "cascade fixture is addressable");
    if (idx < 0) return;
    LunaElement *probe = &elements[idx];
    check_near(probe->css_width, 20.0f, 0.01f,
               "!important color does not incorrectly promote sibling width");
    check_near(probe->t_r, 1.0f, 0.001f, "important color wins later normal color");
    check_near(probe->t_b, 0.0f, 0.001f, "important red remains red");
}

static void test_live_conic_progress(void) {
    luna_reset_css();
    luna_parse_html("<body><div id=\"ring\" class=\"ring\"></div></body>");
    luna_parse_css(":root{--progress:0%;--arc:#fff;--track:rgba(255,255,255,.3)}"
                   ".ring{width:140px;height:140px;background:conic-gradient("
                   "from -90deg at 50% 50%,var(--arc) 0%,var(--arc) var(--progress),"
                   "var(--track) var(--progress),var(--track) 100%)}");
    int ring = luna_get_element_by_id("ring");
    check_true(ring >= 0, "live conic progress fixture is addressable");
    if (ring < 0) return;
    check_near(elements[ring].grad_stop_pos[1], 0.0f, 0.001f,
               "initial --progress resolves to 0% on the ring");

    LunaCssVariable vars[] = { {"--progress", "55%"} };
    luna_css_set_variables(vars, 1);
    check_near(elements[ring].grad_stop_pos[1], 0.55f, 0.001f,
               "luna_css_set_variables advances the conic hard stop");
    check_near(elements[ring].grad_stop_pos[2], 0.55f, 0.001f,
               "luna_css_set_variables moves both progress stops together");
}

static void test_live_custom_properties(void) {
    luna_reset_css();
    luna_parse_html("<body><div id=\"variable-box\">x</div></body>");
    luna_parse_css(":root{--box-width:10px;--box-color:#123456}"
                   "#variable-box{width:var(--box-width);background:var(--box-color)}");
    int idx = luna_get_element_by_id("variable-box");
    int rules_before = rule_count;
    check_true(idx >= 0, "custom-property fixture is addressable");
    if (idx < 0) return;
    check_near(elements[idx].css_width, 10.0f, 0.01f,
               "initial custom-property length resolves");
    LunaCssVariable vars[] = {
        {"--box-width", "37px"}, {"--box-color", "#abcdef"}
    };
    luna_css_set_variables(vars, 2);
    check_true(rule_count == rules_before,
               "custom-property update does not append or reparse rules");
    check_near(elements[idx].css_width, 37.0f, 0.01f,
               "custom-property length updates in place");
    check_near(elements[idx].r, 171.0f / 255.0f, 0.001f,
               "custom-property color updates in place");
}

/* Custom properties cascade and inherit per element: a later rule that does
 * not match must not replace the value an ancestor declared. */
static void test_scoped_custom_properties(void) {
    luna_reset_css();
    luna_parse_html("<body><div class=\"light\"><p id=\"scoped\">x</p></div>"
                    "<div class=\"dark\"><p id=\"scoped-dark\" style=\"--pad:6px\">x</p></div>"
                    "<p id=\"scoped-none\">x</p></body>");
    luna_parse_css(".light{--bg:#ff0000}.dark{--bg:#00ff00}"
                   "p{background:var(--bg);width:var(--pad,3px);--twice:var(--pad,3px)}"
                   "#scoped-none{height:var(--twice)}");
    int a = luna_get_element_by_id("scoped");
    int b = luna_get_element_by_id("scoped-dark");
    int c = luna_get_element_by_id("scoped-none");
    check_true(a >= 0 && b >= 0 && c >= 0, "scoped custom-property fixture is addressable");
    if (a < 0 || b < 0 || c < 0) return;
    check_near(elements[a].r, 1.0f, 0.001f, "custom property inherits from its own ancestor");
    check_near(elements[b].g, 1.0f, 0.001f, "sibling subtree sees its own value");
    check_near(elements[c].a, 0.0f, 0.001f, "undefined var() without fallback is dropped");
    check_near(elements[a].css_width, 3.0f, 0.01f, "var() fallback applies");
    check_near(elements[b].css_width, 6.0f, 0.01f, "inline custom property is seen");
    check_near(elements[c].css_height, 3.0f, 0.01f, "custom property referencing var() resolves");
}

/* <body> is the document root; the <html> above it is implied, so `html X`
 * and `html > body` selectors match.  A custom property built from an
 * undefined var() is invalid: var() of it takes its fallback. */
static void test_implied_html_and_invalid_vars(void) {
    luna_reset_css();
    luna_reset_document();
    luna_parse_html("<body class=\"t-light\"><div id=\"html-desc\">x</div></body>");
    luna_parse_css("html body.t-light{--ib:#0000ff}html>body{--w:21px}"
                   "html > div{height:9px}"
                   "#html-desc{--iv:var(--nowhere);background:var(--ib);"
                   "color:var(--iv,#00ff00);width:var(--w)}");
    int d = luna_get_element_by_id("html-desc");
    check_true(d >= 0, "implied-html fixture is addressable");
    if (d < 0) return;
    check_near(elements[d].b, 1.0f, 0.001f, "html descendant selector reaches body");
    check_near(elements[d].css_width, 21.0f, 0.01f, "html > body matches");
    check_true(!elements[d].has_css_height, "html > div does not match body's child");
    check_near(elements[d].t_g, 1.0f, 0.001f, "invalid custom property takes the fallback");
}

/* Long data: URLs pass through fixed value buffers as short keys that decode
 * back to the original bytes. */
static void test_long_data_url(void) {
    static char css[4096];
    char payload[2049];
    memset(payload, 'A', sizeof payload - 1);
    payload[sizeof payload - 1] = '\0';
    snprintf(css, sizeof css, ":root{--logo:url(data:image/png;base64,%s)}"
             "#data-img{background-image:var(--logo)}", payload);
    luna_reset_css();
    luna_parse_html("<body><div id=\"data-img\">x</div></body>");
    luna_parse_css(css);
    int d = luna_get_element_by_id("data-img");
    check_true(d >= 0 && strncmp(elements[d].bg_image_path, "data:@", 6) == 0,
               "long data: URL reaches the element as a key");
    long n = 0;
    unsigned char* bytes = d >= 0 ? data_url_bytes(elements[d].bg_image_path, &n) : NULL;
    check_true(bytes && n == 2048 / 4 * 3, "data: URL key decodes to the full payload");
    free(bytes);
}

/* background-size percentages are of the box; auto keeps the aspect. */
static void test_background_size_units(void) {
    luna_reset_css();
    luna_parse_html("<body><div id=\"bgs-a\">x</div><div id=\"bgs-b\">x</div><div id=\"bgs-c\">x</div></body>");
    luna_parse_css("#bgs-a{width:400px;height:200px;background-size:100% 100%}"
                   "#bgs-b{width:400px;height:200px;background-size:50%}"
                   "#bgs-c{width:400px;height:200px;background-size:auto}");
    int a = luna_get_element_by_id("bgs-a"), b = luna_get_element_by_id("bgs-b");
    int c = luna_get_element_by_id("bgs-c");
    check_true(a >= 0 && b >= 0 && c >= 0, "background-size fixture is addressable");
    if (a < 0 || b < 0 || c < 0) return;
    float ox, oy, w, h;
    bg_image_dest_rect(&elements[a], 400.0f, 200.0f, 100, 50, &ox, &oy, &w, &h);
    check_near(w, 400.0f, 0.01f, "background-size 100% spans the box width");
    check_near(h, 200.0f, 0.01f, "background-size 100% spans the box height");
    bg_image_dest_rect(&elements[b], 400.0f, 200.0f, 100, 50, &ox, &oy, &w, &h);
    check_near(w, 200.0f, 0.01f, "background-size 50% is half the box width");
    check_near(h, 100.0f, 0.01f, "background-size auto height keeps the aspect");
    bg_image_dest_rect(&elements[c], 400.0f, 200.0f, 100, 50, &ox, &oy, &w, &h);
    check_near(w, 100.0f, 0.01f, "background-size auto is the image's own width, not the box's");
    check_near(h, 50.0f, 0.01f, "background-size auto is the image's own height, not the box's");
}

static void test_dynamic_ancestor_selector(void) {
    luna_window_width = 320.0f;
    luna_window_height = 200.0f;
    luna_reset_css();
    luna_parse_html("<body><button id=\"tip-host\" class=\"tooltip\">Save"
                    "<span id=\"tip-text\" class=\"tooltip-text\">Help</span>"
                    "</button></body>");
    luna_parse_css("body{margin:0}.tooltip{position:absolute;left:20px;top:20px;"
                   "width:100px;height:44px}.tooltip-text{opacity:0;visibility:hidden}"
                   ".tooltip:hover .tooltip-text,.tooltip:focus .tooltip-text{"
                   "opacity:1;visibility:visible}");
    update_layout_pass();
    int host = luna_get_element_by_id("tip-host");
    int text = luna_get_element_by_id("tip-text");
    check_true(host >= 0 && text >= 0, "tooltip fixtures are addressable");
    if (host < 0 || text < 0) return;
    check_true(elements[text].visibility_hidden && elements[text].opacity == 0.0f,
               "tooltip starts hidden");

    recompute_hover(NULL, elements[host].x + 8.0, elements[host].y + 8.0);
    check_true(!elements[text].visibility_hidden && elements[text].opacity == 1.0f,
               "hovered ancestor reveals tooltip descendant");
    recompute_hover(NULL, 300.0, 180.0);
    check_true(elements[text].visibility_hidden && elements[text].opacity == 0.0f,
               "leaving ancestor hides tooltip descendant");

    luna_focus_element(host);
    check_true(!elements[text].visibility_hidden && elements[text].opacity == 1.0f,
               "focused ancestor reveals tooltip descendant");
    luna_focus_element(-1);
}

static void test_transform_none_reset(void) {
    luna_window_width = 320.0f;
    luna_window_height = 200.0f;
    luna_reset_css();
    luna_parse_html("<body><div id=\"dock\"></div></body>");
    luna_parse_css("body{margin:0}#dock{width:120px;height:40px;"
                   "transform:translateX(-50%) scale(1.25) rotate(12deg)}"
                   "#dock.layer{transform:none}");
    update_layout_pass();
    int dock = luna_get_element_by_id("dock");
    check_true(dock >= 0, "transform:none fixture is addressable");
    if (dock < 0) return;
    check_true(elements[dock].transform_tx < -59.0f,
               "base percentage translation is initially applied");
    luna_update_classes(dock, NULL, "layer");
    check_near(elements[dock].transform_tx, 0.0f, 0.001f,
               "transform:none resets translation");
    check_near(elements[dock].transform_ty, 0.0f, 0.001f,
               "transform:none resets vertical translation");
    check_near(elements[dock].transform_scale, 1.0f, 0.001f,
               "transform:none resets scale");
    check_near(elements[dock].transform_rotate, 0.0f, 0.001f,
               "transform:none resets rotation");
}

static void test_ancestor_scale_transform(void) {
    luna_window_width = 640.0f;
    luna_window_height = 480.0f;
    luna_reset_css();
    luna_parse_html("<body><div id=\"stage\"><div id=\"child\"></div></div></body>");
    luna_parse_css("body{margin:0}#stage{position:absolute;left:100px;top:100px;"
                   "width:200px;height:100px}#child{position:absolute;left:20px;"
                   "top:40px;width:50px;height:20px}");
    update_layout_pass();

    int stage = luna_get_element_by_id("stage");
    int child = luna_get_element_by_id("child");
    check_true(stage >= 0 && child >= 0,
               "ancestor transform fixture is addressable");
    if (stage < 0 || child < 0) return;

    /* An animated transform writes cur_scale directly between layout passes. */
    elements[stage].cur_scale = 0.5f;
    rc_build();
    float x, y, w, h;
    rc_element_draw_bounds(child, &x, &y, &w, &h);
    check_near(x, 160.0f, 0.01f,
               "ancestor scale moves a child around the ancestor center");
    check_near(y, 145.0f, 0.01f,
               "ancestor scale maps the child vertical position");
    check_near(w, 25.0f, 0.01f,
               "ancestor scale changes child paint width");
    check_near(h, 10.0f, 0.01f,
               "ancestor scale changes child paint height");
}

static void test_touch_input(void) {
    LunaTouchEvent event;
    LunaTouchEvent active;
    luna_window_width = 320.0f;
    luna_window_height = 240.0f;
    luna_reset_css();
    luna_parse_html("<body><button id=\"tap\">Tap</button>"
                    "<div id=\"scroller\"><div id=\"content\">content</div></div></body>");
    luna_parse_css("body{margin:0}#tap{width:100px;height:40px}"
                   "#scroller{width:120px;height:80px;overflow:auto}"
                   "#content{width:300px;height:240px}");
    update_layout_pass();
    int tap = luna_get_element_by_id("tap");
    int scroller = luna_get_element_by_id("scroller");
    check_true(tap >= 0 && scroller >= 0, "touch fixtures are addressable");
    if (tap < 0 || scroller < 0) return;
    luna_set_on_click(tap, count_touch_click);
    touch_clicks = 0;

    memset(&event, 0, sizeof(event));
    event.id = 41; event.phase = LUNA_TOUCH_DOWN;
    event.tool = LUNA_TOUCH_TOOL_FINGER;
    event.x = elements[tap].x + 20.0; event.y = elements[tap].y + 20.0;
    event.pressure = 0.75f;
    luna_touch(&event);
    check_true(luna_touch_count() == 1, "touch down tracks one active contact");
    check_true(luna_touch_get(0, &active) && active.id == 41 &&
               fabsf(active.pressure - 0.75f) < 0.001f,
               "active touch preserves id and pressure");
    event.phase = LUNA_TOUCH_UP; event.pressure = 0.0f;
    luna_touch(&event);
    check_true(touch_clicks == 1, "touch tap activates the hit control once");
    check_true(luna_touch_count() == 0, "touch up removes the active contact");

    event.id = 42; event.phase = LUNA_TOUCH_DOWN; event.pressure = 1.0f;
    event.x = elements[scroller].x + 30.0;
    event.y = elements[scroller].y + 60.0;
    luna_touch(&event);
    event.phase = LUNA_TOUCH_MOVE; event.y -= 35.0;
    luna_touch(&event);
    check_true(elements[scroller].scroll_top > 25.0f,
               "one-finger pan scrolls the touched overflow container");
    event.phase = LUNA_TOUCH_UP; event.pressure = 0.0f;
    luna_touch(&event);
    check_true(touch_clicks == 1, "a touch pan does not synthesize a click");
}

static void test_hover_preserves_inherited_icon_face(void) {
    luna_window_width = 640.0f;
    luna_window_height = 480.0f;
    luna_reset_css();
    luna_parse_html("<body><div class=\"stab\" id=\"tab\"><span class=\"stab_icon luna_icon\" id=\"icon\">&#xf013;</span> Applications</div></body>");
    luna_parse_css(".luna_icon{font-family:'Luna Symbols'}"
                   ".stab{display:flex;color:#aaa}.stab:hover{color:#fff}"
                   ".stab_icon{margin-right:8px;font-size:12px}");
    update_layout_pass();

    int tab = luna_get_element_by_id("tab");
    int icon = luna_get_element_by_id("icon");
    check_true(tab >= 0 && icon >= 0, "hover icon fixture is addressable");
    if (tab < 0 || icon < 0) return;
    check_true(elements[icon].font_face == 1,
               "icon family is selected before hover");
    check_true(elements[tab].has_inline_text_flow,
               "icon followed by direct label has anonymous flex placement");
    float label_x = elements[tab].inline_text_x;
    luna_mouse_move(elements[icon].x + 1.0, elements[icon].y + 1.0);
    check_true(elements[icon].font_face == 1,
               "hover descendant restyle preserves icon family");
    check_true(elements[tab].has_inline_text_flow,
               "paint-only hover preserves anonymous flex placement");
    check_near(elements[tab].inline_text_x, label_x, 0.001f,
               "paint-only hover keeps label after its icon");
}

static void test_wrapping_flex_overflow_scroll(void) {
    luna_window_width = 640.0f;
    luna_window_height = 480.0f;
    luna_reset_css();
    luna_parse_html("<body><div id=\"launchpad\"><input id=\"search\"><div id=\"grid\">"
                    "<div class=\"app\"></div><div class=\"app\"></div>"
                    "<div class=\"app\"></div><div class=\"app\"></div>"
                    "<div class=\"app\"></div><div class=\"app\"></div>"
                    "<div class=\"app\"></div><div class=\"app\"></div>"
                    "</div><div id=\"hint\">hint</div></div></body>");
    luna_parse_css("body{margin:0}#launchpad{position:absolute;inset:0;display:flex;"
                   "flex-direction:column;align-items:center;padding:30px 0 10px;"
                   "min-height:0;overflow:hidden}#search{width:180px;height:30px;flex:0 0 30px}"
                   "#grid{width:220px;flex:1 1 0;min-height:0;padding:10px;"
                   "display:flex;flex-direction:row;flex-wrap:wrap;align-content:flex-start;"
                   "gap:10px;overflow-y:auto}.app{width:100px;height:100px;flex:none}"
                   "#hint{height:20px;flex:0 0 20px}");
    update_layout_pass();

    int grid = luna_get_element_by_id("grid");
    check_true(grid >= 0, "wrapping overflow fixture is addressable");
    if (grid < 0) return;
    check_true(elements[grid].scroll_content_h >
               elements[grid].h - elements[grid].pad_t - elements[grid].pad_b,
               "wrapped flex lines contribute to vertical scroll extent");

    luna_mouse_move(elements[grid].x + 20.0, elements[grid].y + 20.0);
    luna_scroll(0.0, -1.0);
    check_true(elements[grid].scroll_dest_top > 0.0f,
               "mouse wheel scrolls a wrapping flex overflow container");
}

/* A content-box wrapping row inside a padded column flex: the parent's
 * intrinsic measure must pack border boxes against the content width, or
 * the following sibling is placed over the last wrapped line. */
static void test_wrapping_row_in_column_measure(void) {
    luna_window_width = 1280.0f;
    luna_window_height = 720.0f;
    luna_reset_css();
    luna_parse_html("<body><div id=\"panel\"><div id=\"cards\">"
                    "<div class=\"card\"></div><div class=\"card\"></div><div class=\"card\"></div>"
                    "<div class=\"card\"></div><div class=\"card\"></div><div class=\"card\"></div>"
                    "<div class=\"card\"></div><div class=\"card\"></div><div class=\"card\"></div>"
                    "<div class=\"card\"></div></div><div id=\"below\">x</div></div></body>");
    luna_parse_css("body{margin:0}#panel{position:absolute;right:28px;top:28px;bottom:28px;width:440px;"
                   "padding:22px;display:flex;flex-direction:column}"
                   "#cards{display:flex;flex-wrap:wrap;gap:8px}"
                   ".card{width:80px;height:76px;border:3px solid #fff}");
    update_layout_pass();
    int cards = luna_get_element_by_id("cards"), below = luna_get_element_by_id("below");
    check_true(cards >= 0 && below >= 0, "wrapping-row measure fixture is addressable");
    if (cards < 0 || below < 0) return;
    check_near(elements[cards].h, 3.0f * 82.0f + 2.0f * 8.0f, 0.5f, "four 86px cards per 440px line: three lines");
    check_true(elements[below].y >= elements[cards].y + elements[cards].h - 0.5f,
               "sibling after a wrapping row starts below its last line");
}

/* `transition: transform` eases only the transform: losing a highlight
 * class must swap the background at once, not fade it out.  A click on an
 * element's child must reach the onclick of the element that owns it. */
static int bubbled_clicks;
static void count_bubbled_click(LunaElement *element) { (void)element; bubbled_clicks++; }
static void test_transition_property_and_click_bubbling(void) {
    luna_window_width = 640.0f;
    luna_window_height = 480.0f;
    luna_reset_css();
    luna_parse_html("<body><div id=\"tcard\" class=\"tcard on\"><div id=\"tdot\" class=\"tdot\"></div></div></body>");
    luna_parse_css("body{margin:0}.tcard{position:absolute;left:10px;top:10px;width:80px;height:80px;"
                   "background:#0000ff;transition:transform 0.1s}.tcard.on{background:#ff0000;transform:scale(1.2)}"
                   ".tdot{width:40px;height:40px;background:#00ff00}");
    update_layout_pass();
    int card = luna_get_element_by_id("tcard");
    check_true(card >= 0, "transition fixture is addressable");
    if (card < 0) return;
    for (int i = 0; i < 60; i++) update_animations(1.0 / 60.0);
    luna_remove_class(card, "on");
    update_layout_pass();
    update_animations(1.0 / 60.0);
    check_near(elements[card].cur_r, elements[card].r, 0.001f, "untransitioned background snaps (red channel)");
    check_near(elements[card].cur_b, elements[card].b, 0.001f, "untransitioned background snaps (blue channel)");
    check_true(elements[card].cur_scale > 1.0f, "the named transform still eases");
    for (int i = 0; i < 6; i++) update_animations(1.0 / 60.0);
    check_true(fabsf(elements[card].cur_scale - 1.0f) < 0.05f, "a 0.1 s transition has landed after 0.1 s");

    luna_set_on_click(card, count_bubbled_click);
    bubbled_clicks = 0;
    luna_mouse_move(30.0, 30.0);
    luna_mouse_button(LUNA_MOUSE_BUTTON_LEFT, LUNA_PRESS, 0, 30.0, 30.0);
    luna_mouse_button(LUNA_MOUSE_BUTTON_LEFT, LUNA_RELEASE, 0, 30.0, 30.0);
    check_true(bubbled_clicks == 1, "a click on a child fires its ancestor's onclick");
}

/* border-radius percentages are relative to the box, not pixels. */
static void test_percentage_border_radius(void) {
    luna_window_width = 800.0f;
    luna_window_height = 600.0f;
    luna_reset_css();
    luna_parse_html("<body><div id=\"blob\"></div><div id=\"pill\"></div></body>");
    luna_parse_css("body{margin:0}#blob{width:300px;height:300px;border-radius:50%}"
                   "#pill{width:200px;height:60px;border-radius:12px 50%}");
    update_layout_pass();
    int blob = luna_get_element_by_id("blob"), pill = luna_get_element_by_id("pill");
    check_true(blob >= 0 && pill >= 0, "radius fixture is addressable");
    if (blob < 0 || pill < 0) return;
    check_near(elements[blob].rad_c[0], 150.0f, 0.5f, "50% of a 300px box is a 150px corner (a circle)");
    check_near(elements[pill].rad_c[0], 12.0f, 0.01f, "pixel corners stay pixels");
    check_near(elements[pill].rad_c[1], 30.0f, 0.5f, "a percentage corner follows the shorter side");
}

static void test_calc_viewport_length(void) {
    float value = 0.0f, offset = 0.0f;
    int percent = 0;
    check_true(parse_length_calc("calc(100vh - 36px)",
                                 &value, &percent, &offset),
               "calc viewport length is parsed");
    check_true(percent == 1, "calc vh length keeps a viewport ratio");
    check_near(value, 1.0f, 0.001f, "calc vh ratio is normalized");
    check_near(offset, -36.0f, 0.001f, "calc vh pixel offset is retained");
}

static void test_overlay_render_order(void) {
    luna_reset_document();luna_reset_css();
    g_a11y_live_until=0;g_a11y_live_msg[0]=0;g_focus_via_keyboard=0;
    luna_window_width=960;luna_window_height=680;
    luna_parse_css("body{margin:0;overflow:hidden;}button{position:absolute;left:152px;top:234px;width:552px;height:40px;}.hidden{display:none;}");
    luna_parse_html("<body><button id='query'>Search</button></body>");
    luna_ensure_element_capacity(elem_count+1);
    build_render_order();
    /* Spare slots on a fresh allocation are zero-filled; an earlier test's
     * identity permutation must not accidentally mask the missing rebuild. */
    render_order[elem_count]=0;
    /* Input can build the order before the first layout creates overlays. */
    update_layout_pass();
    build_render_order();
    int seen_root=0,seen_overlay=0,overlay=get_element_by_id("luna_a11y_bar");
    for (int i=0;i<elem_count;++i) {
        if (render_order[i]==0) ++seen_root;
        if (render_order[i]==overlay) ++seen_overlay;
    }
    check_true(overlay>=0 && seen_root==1 && seen_overlay==1,
               "appended accessibility overlay invalidates the complete paint/hit order");
    check_true(luna_element_at_point(240,252)==get_element_by_id("query"),
               "appending an accessibility overlay leaves underlying controls clickable");
}

/* Synthetic bold changes ink coverage, not glyph advances.  The Android
   Paint bridge and host line breaking must agree even without a bold face. */
static void test_synthetic_bold_metrics(void) {
    int saved_loaded = font_loaded;
    check_true(luna_prepare_font_metrics(), "font metrics available");
    int saved_bold_loaded = bold_font_loaded;
    bold_font_loaded = 0;
    const char *samples[] = {"番組", "すべて", "Label"};
    for (int i = 0; i < 3; ++i) {
        float width = luna_measure_text(samples[i], 26.0f, 1);
        text_metrics_begin(26.0f, 1, 0, NULL);
        check_near(measure_text_width(NULL, samples[i]), width, 0.001f,
                   "synthetic bold line layout agrees with Paint measurement");
        check_true(count_text_lines(NULL, samples[i], ceilf(width), 0.0f, 32.0f,
                                   10, 0, 0, 0) == 1,
                   "text fitting its measured width stays on one line");
        text_metrics_end();
    }
    bold_font_loaded = saved_bold_loaded;
    font_loaded = saved_loaded;
}

static void test_position_override(void) {
    luna_reset_css();
    luna_parse_html("<body><div id=\"popup\"></div></body>");
    luna_parse_css("#popup{position:absolute;left:10%;top:20%}");
    int idx = luna_get_element_by_id("popup");
    check_true(idx >= 0, "popup fixture is addressable");
    if (idx < 0) return;
    luna_set_position(idx, 37.0f, 51.0f);
    LunaElement *popup = &elements[idx];
    update_element_style(popup);
    check_true(!popup->pct_left && !popup->pct_top, "popup retains pixel coordinates");
    check_near(popup->raw_left, 37.0f, 0.01f, "popup left survives restyling");
    check_near(popup->raw_top, 51.0f, 0.01f, "popup top survives restyling");
}

static void test_bold_collection(void) {
    /* Two faces at 20 and 48. The second points to a shared OS/2 table at 76. */
    unsigned char data[140] = {0};
    memcpy(data, "ttcf", 4);
    data[11] = 2;
    data[15] = 20;
    data[19] = 48;
    data[53] = 1;
    memcpy(data + 60, "OS/2", 4);
    data[71] = 76;
    data[75] = 64;
    data[80] = 2;
    data[81] = 188; /* weight 700 */
    data[83] = 5;
    check_true(bold_face_offset(data, sizeof data) == 48, "select upright bold face");
    check_true(bold_face_offset(data, sizeof data - 1) == 20, "skip truncated OS/2 table");
    data[139] = 1;
    check_true(bold_face_offset(data, sizeof data) == 20, "skip italic bold face");
}

int main(void) {
    test_bold_collection();
    test_position_override();
    test_synthetic_bold_metrics();
    test_example_layout();
    test_gradient_geometry_and_color();
    test_conic_and_ellipse_cascade();
    test_declaration_level_important();
    test_live_conic_progress();
    test_live_custom_properties();
    test_scoped_custom_properties();
    test_implied_html_and_invalid_vars();
    test_long_data_url();
    test_background_size_units();
    test_dynamic_ancestor_selector();
    test_transform_none_reset();
    test_ancestor_scale_transform();
    test_touch_input();
    test_hover_preserves_inherited_icon_face();
    test_wrapping_flex_overflow_scroll();
    test_wrapping_row_in_column_measure();
    test_transition_property_and_click_bubbling();
    test_percentage_border_radius();
    test_calc_viewport_length();
    test_overlay_render_order();
    if (failures) {
        fprintf(stderr, "%d CSS parity check(s) failed\n", failures);
        return 1;
    }
    puts("CSS parity checks passed");
    return 0;
}
