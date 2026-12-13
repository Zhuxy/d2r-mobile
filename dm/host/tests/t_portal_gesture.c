#include "../../ios/Sources/dm_touch_controls.h"
#include <stdio.h>

static int bad, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++bad; printf("portal gesture failed at line %d\n", __LINE__); } } while (0)

/* 二合一钮触发回城时手势层直接调宿主（本测试里是弱定义，换成计数） | the gesture layer calls the host directly when the dual-use button opens the town portal (weak in the layer, replaced with a counter here) */
static int homes;
void dm_world_portal_home_request(void) { ++homes; }

int main(void) {
    dm_tc_state s; dm_tc_init(&s, 1000, 600); dm_tc_set_portal_tp(&s, 1);
    const dm_tc_target *p = &s.layout.target[DM_TC_PORTAL];
    float x = p->x, y = p->y, out = x - p->r - 40;

    /* 短按（不到 1 秒）= 传送 | a short tap (under 1 second) = Teleport */
    dm_tc_begin_at(&s, 0, x, y, 1.0); dm_tc_end_at(&s, 0, 1.12);
    CHECK(s.portal_tp_seq == 1 && s.portal_town_seq == 0 && homes == 0);

    /* 按住 0.6 秒就松手：仍是短按传送 | held 0.6 seconds and released: still a short tap, Teleport */
    dm_tc_begin_at(&s, 0, x, y, 2.0); dm_tc_tick(&s, 2.6); dm_tc_end_at(&s, 0, 2.7);
    CHECK(s.portal_tp_seq == 2 && s.portal_town_seq == 0 && homes == 0);

    /* 按住满 1 秒：当场回城（不用拖出），松手不再传送 | held a full second: the town portal fires on the spot (no drag), and the release no longer Teleports */
    dm_tc_begin_at(&s, 0, x, y, 3.0); dm_tc_tick(&s, 3.9); CHECK(s.portal_town_seq == 0 && homes == 0);
    dm_tc_tick(&s, 4.05); CHECK(s.portal_town_seq == 1 && homes == 1);
    dm_tc_end_at(&s, 0, 4.1); CHECK(s.portal_tp_seq == 2 && s.portal_town_seq == 1 && homes == 1);

    /* 掉帧没有 tick：松手时已满 1 秒，补触发回城 | dropped frames with no tick: 1 second was already up at release, so the town portal fires then */
    dm_tc_begin_at(&s, 0, x, y, 5.0); dm_tc_end_at(&s, 0, 6.2);
    CHECK(s.portal_tp_seq == 2 && s.portal_town_seq == 2 && homes == 2);

    /* 不满 1 秒就滑出：取消长按，不传送也不回城 | slid out before 1 second: the hold is cancelled, neither Teleport nor town portal */
    dm_tc_begin_at(&s, 0, x, y, 7.0); dm_tc_move_at(&s, 0, out, y, 7.2); dm_tc_tick(&s, 8.5); dm_tc_end_at(&s, 0, 8.6);
    CHECK(s.portal_tp_seq == 2 && s.portal_town_seq == 2 && homes == 2);

    /* 系统取消：不施放 | system cancellation: nothing fires */
    dm_tc_begin_at(&s, 0, x, y, 9.0); dm_tc_tick(&s, 9.5); dm_tc_cancel_finger(&s, 0);
    CHECK(s.portal_tp_seq == 2 && s.portal_town_seq == 2 && homes == 2);

    /* 手指移到远处再回来（满 1 秒前移动过）：仍算取消 | moving away and back (moved before the full second): still cancelled */
    dm_tc_begin_at(&s, 0, x, y, 10.0); dm_tc_move_at(&s, 0, out, y, 10.2); dm_tc_move_at(&s, 0, x, y, 10.4); dm_tc_tick(&s, 11.5); dm_tc_end_at(&s, 0, 11.6);
    CHECK(s.portal_tp_seq == 2 && s.portal_town_seq == 2 && homes == 2);

    printf("portal gesture: %d checks, %d failures\n", checks, bad);
    return bad != 0;
}
