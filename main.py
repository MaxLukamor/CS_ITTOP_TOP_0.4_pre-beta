import ctypes
import math
import os
import sys
import pygame

base_path = getattr(sys, "_MEIPASS", os.path.dirname(os.path.abspath(__file__)))
dll_path = os.path.join(base_path, "game_core.dll")

if not os.path.exists(dll_path):
    sys.exit(1)

core = ctypes.CDLL(dll_path)

class RayHit(ctypes.Structure):
    _pack_ = 1
    _fields_ = [
        ("dist", ctypes.c_float),
        ("side", ctypes.c_int),
        ("corner", ctypes.c_int),
        ("texU", ctypes.c_float),
    ]

class EnemyData(ctypes.Structure):
    _pack_ = 1
    _fields_ = [
        ("id", ctypes.c_int),
        ("nik", ctypes.c_char * 32),
        ("x", ctypes.c_float),
        ("y", ctypes.c_float),
        ("z", ctypes.c_float),
        ("hp", ctypes.c_int),
        ("kills", ctypes.c_int),
        ("level", ctypes.c_int),
        ("godMode", ctypes.c_int),
    ]

class GameState(ctypes.Structure):
    _pack_ = 1
    _fields_ = [
        ("myX", ctypes.c_float),
        ("myY", ctypes.c_float),
        ("myZ", ctypes.c_float),
        ("myAngle", ctypes.c_float),
        ("myId", ctypes.c_int),
        ("hp", ctypes.c_int),
        ("maxHp", ctypes.c_int),
        ("armor", ctypes.c_int),
        ("maxArmor", ctypes.c_int),
        ("level", ctypes.c_int),
        ("xp", ctypes.c_int),
        ("nextLevelXp", ctypes.c_int),
        ("godMode", ctypes.c_int),
        ("weaponId", ctypes.c_int),
        ("ammo", ctypes.c_int),
        ("maxAmmo", ctypes.c_int),
        ("kills", ctypes.c_int),
        ("online", ctypes.c_int),
        ("reloading", ctypes.c_int),
        ("shootTimer", ctypes.c_int),
        ("redScreenTimer", ctypes.c_int),
        ("medkitActive", ctypes.c_int),
        ("medkitX", ctypes.c_float),
        ("medkitY", ctypes.c_float),
        ("akActive", ctypes.c_int),
        ("akX", ctypes.c_float),
        ("akY", ctypes.c_float),
        ("hasTempAK", ctypes.c_int),
        ("eventMsg", ctypes.c_char * 128),
        ("bannerMsg", ctypes.c_char * 128),
        ("bannerType", ctypes.c_int),
    ]

WEAPON_NAMES = {
    1: "Pistol",
    2: "Tec-9",
    3: "UMP-45",
    4: "Galil AR",
    5: "AK-47",
    6: "HK416 Ext",
    7: "Machine Gun",
}

core.SetDirectIP.argtypes = [ctypes.c_char_p]
core.InitGame.argtypes = [ctypes.c_char_p]
core.InitGame.restype = ctypes.c_bool
core.UpdateInput.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_float, ctypes.c_int, ctypes.c_int, ctypes.c_int]
core.AdminCommand.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.c_int]
core.CastRays.argtypes = [ctypes.POINTER(RayHit), ctypes.c_int, ctypes.c_float]
core.GetEnemies.argtypes = [ctypes.POINTER(EnemyData), ctypes.c_int]
core.GetEnemies.restype = ctypes.c_int
core.GetGameState.argtypes = [ctypes.POINTER(GameState)]
core.GetMapData.argtypes = [ctypes.c_char_p]

def get_nickname_screen(screen, WIDTH, HEIGHT, font_title, font_hud, font_nick):
    clock = pygame.time.Clock()
    nickname = ""
    error_msg = ""

    while True:
        screen.fill((18, 22, 30))

        title_surf = font_title.render("CS IT TOP TOP", True, (60, 255, 100))
        prompt_surf = font_hud.render("Введите ник (или 'Ник IP_друга' через пробел) и нажмите ENTER:", True, (220, 225, 235))

        screen.blit(title_surf, (WIDTH // 2 - title_surf.get_width() // 2, HEIGHT // 2 - 140))
        screen.blit(prompt_surf, (WIDTH // 2 - prompt_surf.get_width() // 2, HEIGHT // 2 - 60))

        box_w, box_h = 520, 50
        box_rect = pygame.Rect(WIDTH // 2 - box_w // 2, HEIGHT // 2 - 10, box_w, box_h)
        pygame.draw.rect(screen, (30, 36, 48), box_rect)
        pygame.draw.rect(screen, (80, 200, 120), box_rect, 2)

        cursor = "_" if (pygame.time.get_ticks() // 500) % 2 == 0 else ""
        nick_surf = font_hud.render(nickname + cursor, True, (255, 255, 255))
        screen.blit(nick_surf, (box_rect.x + 15, box_rect.y + 14))

        if error_msg:
            err_surf = font_nick.render(error_msg, True, (255, 70, 70))
            screen.blit(err_surf, (WIDTH // 2 - err_surf.get_width() // 2, HEIGHT // 2 + 65))

        hint_surf = font_nick.render("WASD - ходьба | SPACE - прыжок | ЛКМ - огонь | R - перезарядка | TAB - топ", True, (130, 140, 155))
        screen.blit(hint_surf, (WIDTH // 2 - hint_surf.get_width() // 2, HEIGHT - 50))

        pygame.display.flip()

        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                return None
            elif event.type == pygame.KEYDOWN:
                if event.key == pygame.K_ESCAPE:
                    return None
                elif event.key == pygame.K_RETURN or event.key == pygame.K_KP_ENTER:
                    parts = nickname.strip().split()
                    final_nick = parts[0] if parts else "Player"
                    target_ip = parts[1] if len(parts) > 1 else ""
                    core.SetDirectIP(target_ip.encode("utf-8"))
                    if core.InitGame(final_nick.encode("utf-8")):
                        return final_nick
                    else:
                        error_msg = "Ошибка сети! Возможно, порт 54000 уже занят другой копией игры."
                elif event.key == pygame.K_BACKSPACE:
                    nickname = nickname[:-1]
                else:
                    if len(nickname) < 32 and event.unicode.isprintable():
                        nickname += event.unicode
        clock.tick(60)
def draw_scoreboard(screen, WIDTH, VIEW_HEIGHT, font_hud, font_nick, nickname, state, enemies, enemy_count):
    players = [{"nik": nickname, "level": state.level, "kills": state.kills, "is_me": True}]
    for idx in range(enemy_count):
        en = enemies[idx]
        players.append({
            "nik": en.nik.decode("utf-8", errors="ignore"),
            "level": en.level,
            "kills": en.kills,
            "is_me": False
        })
    players.sort(key=lambda p: (p["kills"], p["level"]), reverse=True)

    box_w = 530
    row_h = 34
    box_h = 90 + len(players) * row_h
    box_x = (WIDTH - box_w) // 2
    box_y = max(40, (VIEW_HEIGHT - box_h) // 2)

    overlay = pygame.Surface((box_w, box_h))
    overlay.set_alpha(225)
    overlay.fill((15, 18, 26))
    screen.blit(overlay, (box_x, box_y))
    pygame.draw.rect(screen, (60, 255, 100), (box_x, box_y, box_w, box_h), 2)

    title = font_hud.render("ТОП ИГРОКОВ ПО КИЛЛАМ", True, (60, 255, 100))
    screen.blit(title, (box_x + (box_w - title.get_width()) // 2, box_y + 14))

    header = font_nick.render(f"{'#':<4} {'ИГРОК':<20} {'LVL':<7} {'КИЛЛЫ':<8}", True, (160, 175, 195))
    screen.blit(header, (box_x + 25, box_y + 52))
    pygame.draw.line(screen, (60, 70, 85), (box_x + 20, box_y + 74), (box_x + box_w - 20, box_y + 74), 1)

    for rank, p in enumerate(players, 1):
        y = box_y + 82 + (rank - 1) * row_h
        if p["is_me"]:
            pygame.draw.rect(screen, (30, 65, 45), (box_x + 15, y - 4, box_w - 30, row_h - 4))
            color = (100, 255, 130)
        elif rank == 1:
            color = (255, 220, 70)
        else:
            color = (230, 235, 240)

        row_str = f"{rank:<4} {p['nik']:<20} {p['level']:<7} {p['kills']:<8}"
        row_surf = font_hud.render(row_str, True, color)
        screen.blit(row_surf, (box_x + 25, y))

def draw_admin_menu(screen, WIDTH, VIEW_HEIGHT, font_hud, font_nick, nickname, state, enemies, enemy_count, selected_id):
    targets = [{"id": state.myId, "nik": f"{nickname} (YOU)", "level": state.level, "god": state.godMode}]
    for idx in range(enemy_count):
        en = enemies[idx]
        targets.append({
            "id": en.id,
            "nik": en.nik.decode("utf-8", errors="ignore"),
            "level": en.level,
            "god": en.godMode,
        })

    if not any(t["id"] == selected_id for t in targets):
        selected_id = targets[0]["id"]

    box_w, box_h = 640, 420
    box_x = (WIDTH - box_w) // 2
    box_y = (VIEW_HEIGHT - box_h) // 2

    overlay = pygame.Surface((box_w, box_h))
    overlay.set_alpha(235)
    overlay.fill((18, 20, 28))
    screen.blit(overlay, (box_x, box_y))
    pygame.draw.rect(screen, (255, 180, 40), (box_x, box_y, box_w, box_h), 2)

    title = font_hud.render("АДМИН-ПАНЕЛЬ (F1 - скрыть)", True, (255, 200, 50))
    screen.blit(title, (box_x + 25, box_y + 14))

    rev_rect = pygame.Rect(box_x + box_w - 235, box_y + 10, 210, 32)
    pygame.draw.rect(screen, (170, 45, 45), rev_rect)
    pygame.draw.rect(screen, (255, 255, 255), rev_rect, 2)
    rev_lbl = font_nick.render("ВЫКЛЮЧИТЬ АДМИН ПРАВА", True, (255, 255, 255))
    screen.blit(rev_lbl, (rev_rect.x + (rev_rect.width - rev_lbl.get_width()) // 2, rev_rect.y + 7))

    clickables = []
    current_target = targets[0]
    for i, t in enumerate(targets):
        r_rect = pygame.Rect(box_x + 25, box_y + 55 + i * 34, box_w - 50, 30)
        is_sel = (t["id"] == selected_id)
        if is_sel:
            current_target = t
            pygame.draw.rect(screen, (80, 65, 25), r_rect)
            pygame.draw.rect(screen, (255, 200, 50), r_rect, 2)
        else:
            pygame.draw.rect(screen, (30, 34, 44), r_rect)

        god_txt = "GOD: ON" if t["god"] else "GOD: OFF"
        lbl_txt = f"{t['nik']}  |  LVL {t['level']}  |  {god_txt}"
        screen.blit(font_nick.render(lbl_txt, True, (255, 255, 255)), (r_rect.x + 12, r_rect.y + 7))
        clickables.append(("select", t["id"], r_rect))

    lvl_y = box_y + box_h - 115
    screen.blit(font_nick.render("Выбор уровня для выбранного игрока:", True, (180, 190, 210)), (box_x + 25, lvl_y - 24))

    btn_w = 75
    for lvl in range(1, 8):
        b_rect = pygame.Rect(box_x + 25 + (lvl - 1) * (btn_w + 10), lvl_y, btn_w, 36)
        active = (current_target["level"] == lvl)
        pygame.draw.rect(screen, (50, 140, 70) if active else (40, 48, 62), b_rect)
        pygame.draw.rect(screen, (100, 255, 130) if active else (90, 110, 130), b_rect, 2)
        txt = font_nick.render(f"LVL {lvl}", True, (255, 255, 255))
        screen.blit(txt, (b_rect.x + (btn_w - txt.get_width()) // 2, b_rect.y + 9))
        clickables.append(("set_lvl", lvl, b_rect))

    god_rect = pygame.Rect(box_x + 25, box_y + box_h - 64, box_w - 50, 40)
    god_on = (current_target["god"] != 0)
    pygame.draw.rect(screen, (40, 150, 70) if god_on else (140, 45, 45), god_rect)
    pygame.draw.rect(screen, (255, 255, 255), god_rect, 2)
    god_lbl = font_hud.render(f"РЕЖИМ БОГА (GOD MODE): {'ВКЛЮЧЕН' if god_on else 'ВЫКЛЮЧЕН'}", True, (255, 255, 255))
    screen.blit(god_lbl, (god_rect.x + (god_rect.width - god_lbl.get_width()) // 2, god_rect.y + 10))
    clickables.append(("toggle_god", 0 if god_on else 1, god_rect))
    clickables.append(("revoke_admin", 0, rev_rect))

    return selected_id, clickables

def draw_weapon_viewmodel(screen, cx, VIEW_HEIGHT, weapon_id, shoot_timer, my_z):
    recoil = 14 if shoot_timer > 0 else 0
    bob = int(my_z * 35)
    if weapon_id == 1:
        pygame.draw.rect(screen, (70, 75, 85), (cx - 18, VIEW_HEIGHT - 90 + recoil + bob, 36, 90 - recoil))
        pygame.draw.rect(screen, (40, 45, 50), (cx - 8, VIEW_HEIGHT - 120 + recoil + bob, 16, 35))
        flash_y = VIEW_HEIGHT - 130 + recoil + bob
    elif weapon_id == 2:
        pygame.draw.rect(screen, (55, 60, 65), (cx - 16, VIEW_HEIGHT - 105 + recoil + bob, 32, 105 - recoil))
        pygame.draw.rect(screen, (35, 38, 42), (cx - 10, VIEW_HEIGHT - 145 + recoil + bob, 20, 45))
        pygame.draw.rect(screen, (90, 95, 100), (cx - 6, VIEW_HEIGHT - 165 + recoil + bob, 12, 22))
        flash_y = VIEW_HEIGHT - 175 + recoil + bob
    elif weapon_id == 3:
        pygame.draw.rect(screen, (45, 48, 54), (cx - 20, VIEW_HEIGHT - 115 + recoil + bob, 40, 115 - recoil))
        pygame.draw.rect(screen, (65, 70, 78), (cx - 12, VIEW_HEIGHT - 160 + recoil + bob, 24, 50))
        pygame.draw.rect(screen, (30, 32, 36), (cx - 5, VIEW_HEIGHT - 180 + recoil + bob, 10, 22))
        flash_y = VIEW_HEIGHT - 190 + recoil + bob
    elif weapon_id == 4:
        pygame.draw.rect(screen, (75, 85, 65), (cx - 20, VIEW_HEIGHT - 115 + recoil + bob, 40, 115 - recoil))
        pygame.draw.rect(screen, (50, 55, 50), (cx - 10, VIEW_HEIGHT - 170 + recoil + bob, 20, 60))
        pygame.draw.rect(screen, (35, 38, 35), (cx - 5, VIEW_HEIGHT - 200 + recoil + bob, 10, 32))
        flash_y = VIEW_HEIGHT - 210 + recoil + bob
    elif weapon_id == 5:
        pygame.draw.rect(screen, (150, 95, 40), (cx - 20, VIEW_HEIGHT - 110 + recoil + bob, 40, 110 - recoil))
        pygame.draw.rect(screen, (55, 60, 68), (cx - 9, VIEW_HEIGHT - 165 + recoil + bob, 18, 65))
        pygame.draw.rect(screen, (35, 38, 43), (cx - 5, VIEW_HEIGHT - 195 + recoil + bob, 10, 35))
        flash_y = VIEW_HEIGHT - 205 + recoil + bob
    elif weapon_id == 6:
        pygame.draw.rect(screen, (60, 64, 72), (cx - 22, VIEW_HEIGHT - 120 + recoil + bob, 44, 120 - recoil))
        pygame.draw.rect(screen, (85, 92, 102), (cx - 11, VIEW_HEIGHT - 180 + recoil + bob, 22, 65))
        pygame.draw.rect(screen, (40, 44, 50), (cx - 5, VIEW_HEIGHT - 210 + recoil + bob, 10, 32))
        flash_y = VIEW_HEIGHT - 220 + recoil + bob
    else:
        pygame.draw.rect(screen, (65, 72, 60), (cx - 28, VIEW_HEIGHT - 125 + recoil + bob, 56, 125 - recoil))
        pygame.draw.rect(screen, (45, 50, 55), (cx - 16, VIEW_HEIGHT - 185 + recoil + bob, 32, 65))
        pygame.draw.rect(screen, (95, 100, 108), (cx - 7, VIEW_HEIGHT - 220 + recoil + bob, 14, 38))
        flash_y = VIEW_HEIGHT - 230 + recoil + bob

    if shoot_timer > 0:
        pygame.draw.circle(screen, (255, 220, 60), (cx, flash_y), 22)
def main():
    pygame.init()
    WIDTH, HEIGHT = 1280, 720
    HUD_HEIGHT = 60
    VIEW_HEIGHT = HEIGHT - HUD_HEIGHT
    RAYS = 320
    STRIP_W = WIDTH // RAYS
    FOV = math.pi / 3.0

    screen = pygame.display.set_mode((WIDTH, HEIGHT), pygame.FULLSCREEN | pygame.SCALED)
    pygame.display.set_caption("CS IT TOP TOP")

    font_hud = pygame.font.SysFont("consolas", 19, bold=True)
    font_nick = pygame.font.SysFont("consolas", 16, bold=True)
    font_banner = pygame.font.SysFont("consolas", 36, bold=True)

    nickname = get_nickname_screen(screen, WIDTH, HEIGHT, font_banner, font_hud, font_nick)
    if not nickname:
        pygame.quit()
        return

    pygame.mouse.set_visible(False)
    pygame.event.set_grab(True)

    MAP_W, MAP_H = 48, 32
    map_buf = ctypes.create_string_buffer(MAP_W * MAP_H)
    core.GetMapData(map_buf)
    game_map = [map_buf.raw[y * MAP_W:(y + 1) * MAP_W].decode("ascii") for y in range(MAP_H)]

    hits = (RayHit * RAYS)()
    enemies = (EnemyData * 32)()
    state = GameState()
    z_buffer = [40.0] * RAYS

    clock = pygame.time.Clock()
    running = True

    is_admin = False
    admin_open = False
    admin_selected_id = 0
    admin_clickables = []
    secret_buffer = ""
    admin_unlock_time = 0

    while running:
        delta_angle = 0.0
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                running = False
            elif event.type == pygame.KEYDOWN:
                if event.key == pygame.K_ESCAPE:
                    if admin_open:
                        admin_open = False
                        pygame.mouse.set_visible(False)
                        pygame.event.set_grab(True)
                    else:
                        running = False
                elif event.key == pygame.K_q and not admin_open:
                    running = False
                elif event.key == pygame.K_F1 and is_admin:
                    admin_open = not admin_open
                    pygame.mouse.set_visible(admin_open)
                    pygame.event.set_grab(not admin_open)

                if not is_admin and event.unicode and event.unicode.isascii() and event.unicode.isalpha():
                    secret_buffer = (secret_buffer + event.unicode.lower())[-5:]
                    if secret_buffer == "ittop":
                        is_admin = True
                        admin_unlock_time = pygame.time.get_ticks()
            elif event.type == pygame.MOUSEMOTION and not admin_open:
                delta_angle += event.rel[0] * 0.0025
            elif event.type == pygame.MOUSEBUTTONDOWN and event.button == 1 and admin_open:
                mx, my = event.pos[0], event.pos[1]
                for action, val, rect in admin_clickables:
                    if rect.collidepoint(mx, my):
                        if action == "select":
                            admin_selected_id = val
                        elif action == "set_lvl":
                            core.AdminCommand(admin_selected_id, 1, val)
                        elif action == "toggle_god":
                            core.AdminCommand(admin_selected_id, 2, val)
                        elif action == "revoke_admin":
                            is_admin = False
                            admin_open = False
                            secret_buffer = ""
                            pygame.mouse.set_visible(False)
                            pygame.event.set_grab(True)

        keys = pygame.key.get_pressed()
        mouse_buttons = pygame.mouse.get_pressed()

        if admin_open:
            fwd, bwd, lft, rgt, shoot, reload_btn, jump = 0, 0, 0, 0, 0, 0, 0
        else:
            fwd = 1 if keys[pygame.K_w] else 0
            bwd = 1 if keys[pygame.K_s] else 0
            lft = 1 if keys[pygame.K_a] else 0
            rgt = 1 if keys[pygame.K_d] else 0
            shoot = 1 if mouse_buttons[0] else 0
            reload_btn = 1 if keys[pygame.K_r] else 0
            jump = 1 if keys[pygame.K_SPACE] else 0

        core.UpdateInput(fwd, bwd, lft, rgt, delta_angle, shoot, reload_btn, jump)
        core.CastRays(hits, RAYS, FOV)
        core.GetGameState(ctypes.byref(state))
        enemy_count = core.GetEnemies(enemies, 32)

        z_offset = int(state.myZ * (VIEW_HEIGHT * 0.42))
        horizon_y = max(0, min(VIEW_HEIGHT, (VIEW_HEIGHT // 2) + z_offset))

        screen.fill((18, 22, 30), (0, 0, WIDTH, horizon_y))
        screen.fill((40, 44, 52), (0, horizon_y, WIDTH, VIEW_HEIGHT - horizon_y))

        for i in range(RAYS):
            dist = hits[i].dist
            z_buffer[i] = dist
            if dist >= 39.8:
                continue

            wall_h = int(VIEW_HEIGHT / dist)
            top = (VIEW_HEIGHT - wall_h) // 2 + int(z_offset / max(0.6, dist * 0.65))

            fog = 1.0 / (1.0 + dist * dist * 0.012)
            shade = 1.0 if hits[i].side == 0 else 0.72
            if hits[i].corner:
                r, g, b = int(230 * fog), int(235 * fog), int(255 * fog)
            else:
                r = int(150 * shade * fog)
                g = int(165 * shade * fog)
                b = int(195 * shade * fog)

            pygame.draw.rect(screen, (r, g, b), (i * STRIP_W, top, STRIP_W, wall_h))

        if state.medkitActive:
            mdx = state.medkitX - state.myX
            mdy = state.medkitY - state.myY
            mdist = math.hypot(mdx, mdy)
            angle_to_med = math.atan2(mdy, mdx) - state.myAngle
            while angle_to_med < -math.pi:
                angle_to_med += 2 * math.pi
            while angle_to_med > math.pi:
                angle_to_med -= 2 * math.pi
            if abs(angle_to_med) < FOV / 2.0 + 0.25 and 0.2 < mdist < 39.5:
                mcenter_x = int((0.5 * (angle_to_med / (FOV / 2.0)) + 0.5) * WIDTH)
                mray_idx = max(0, min(RAYS - 1, mcenter_x // STRIP_W))
                if z_buffer[mray_idx] > mdist:
                    m_size = max(16, int((VIEW_HEIGHT / mdist) * 0.38))
                    m_top = (VIEW_HEIGHT // 2) + int((VIEW_HEIGHT / mdist) * 0.12) + int(z_offset / max(0.6, mdist * 0.65))
                    m_left = mcenter_x - m_size // 2
                    pygame.draw.rect(screen, (245, 245, 250), (m_left, m_top, m_size, m_size))
                    ct = max(3, m_size // 5)
                    pygame.draw.rect(screen, (230, 35, 35), (mcenter_x - ct // 2, m_top + 4, ct, m_size - 8))
                    pygame.draw.rect(screen, (230, 35, 35), (m_left + 4, m_top + m_size // 2 - ct // 2, m_size - 8, ct))

        if state.akActive:
            adx = state.akX - state.myX
            ady = state.akY - state.myY
            adist = math.hypot(adx, ady)
            angle_to_ak = math.atan2(ady, adx) - state.myAngle
            while angle_to_ak < -math.pi:
                angle_to_ak += 2 * math.pi
            while angle_to_ak > math.pi:
                angle_to_ak -= 2 * math.pi
            if abs(angle_to_ak) < FOV / 2.0 + 0.25 and 0.2 < adist < 39.5:
                acenter_x = int((0.5 * (angle_to_ak / (FOV / 2.0)) + 0.5) * WIDTH)
                aray_idx = max(0, min(RAYS - 1, acenter_x // STRIP_W))
                if z_buffer[aray_idx] > adist:
                    a_w = max(24, int((VIEW_HEIGHT / adist) * 0.55))
                    a_h = max(14, int((VIEW_HEIGHT / adist) * 0.32))
                    a_top = (VIEW_HEIGHT // 2) + int((VIEW_HEIGHT / adist) * 0.15) + int(z_offset / max(0.6, adist * 0.65))
                    a_left = acenter_x - a_w // 2
                    pygame.draw.rect(screen, (160, 105, 45), (a_left, a_top, a_w, a_h))
                    pygame.draw.rect(screen, (255, 200, 40), (a_left, a_top, a_w, a_h), 2)
                    lbl_surf = font_nick.render("AK-47", True, (255, 220, 60))
                    screen.blit(lbl_surf, (acenter_x - lbl_surf.get_width() // 2, a_top - 20))

        for idx in range(enemy_count):
            en = enemies[idx]
            dx = en.x - state.myX
            dy = en.y - state.myY
            dist = math.hypot(dx, dy)

            angle_to_en = math.atan2(dy, dx) - state.myAngle
            while angle_to_en < -math.pi:
                angle_to_en += 2 * math.pi
            while angle_to_en > math.pi:
                angle_to_en -= 2 * math.pi

            if abs(angle_to_en) < FOV / 2.0 + 0.25 and 0.2 < dist < 39.5:
                center_x = int((0.5 * (angle_to_en / (FOV / 2.0)) + 0.5) * WIDTH)
                ray_idx = max(0, min(RAYS - 1, center_x // STRIP_W))

                if z_buffer[ray_idx] > dist:
                    en_h = int(VIEW_HEIGHT / dist)
                    en_w = max(12, int(en_h * 0.45))
                    en_z_shift = int((state.myZ - en.z) * (VIEW_HEIGHT * 0.42) / max(0.6, dist * 0.65))
                    top_y = (VIEW_HEIGHT - en_h) // 2 + en_z_shift
                    left_x = center_x - en_w // 2

                    head_h = max(4, en_h // 5)
                    pygame.draw.rect(screen, (220, 40, 40), (left_x, top_y + head_h, en_w, en_h - head_h))
                    pygame.draw.rect(screen, (255, 210, 50), (center_x - en_w // 4, top_y, en_w // 2, head_h))

                    nik_str = f"{en.nik.decode('utf-8', errors='ignore')} [LVL {en.level}]"
                    txt_surf = font_nick.render(nik_str, True, (255, 240, 80))
                    screen.blit(txt_surf, (center_x - txt_surf.get_width() // 2, max(5, top_y - 22)))

        cx, cy = WIDTH // 2, VIEW_HEIGHT // 2
        pygame.draw.line(screen, (50, 255, 50), (cx - 10, cy), (cx + 10, cy), 2)
        pygame.draw.line(screen, (50, 255, 50), (cx, cy - 10), (cx, cy + 10), 2)

        draw_weapon_viewmodel(screen, cx, VIEW_HEIGHT, state.weaponId, state.shootTimer, state.myZ)

        if state.redScreenTimer > 0:
            red_overlay = pygame.Surface((WIDTH, VIEW_HEIGHT))
            red_overlay.set_alpha(90)
            red_overlay.fill((255, 0, 0))
            screen.blit(red_overlay, (0, 0))

        cell = 5
        map_x0 = WIDTH - MAP_W * cell - 15
        map_y0 = 15
        for my in range(MAP_H):
            for mx in range(MAP_W):
                c = (160, 175, 200) if game_map[my][mx] == '#' else (30, 34, 42)
                pygame.draw.rect(screen, c, (map_x0 + mx * cell, map_y0 + my * cell, cell, cell))

        if state.medkitActive:
            pygame.draw.circle(screen, (0, 220, 255), (int(map_x0 + state.medkitX * cell), int(map_y0 + state.medkitY * cell)), 3)

        if state.akActive:
            pygame.draw.circle(screen, (255, 180, 0), (int(map_x0 + state.akX * cell), int(map_y0 + state.akY * cell)), 4)

        for idx in range(enemy_count):
            en = enemies[idx]
            pygame.draw.circle(screen, (255, 50, 50), (int(map_x0 + en.x * cell), int(map_y0 + en.y * cell)), 3)

        px, py = int(map_x0 + state.myX * cell), int(map_y0 + state.myY * cell)
        pygame.draw.circle(screen, (50, 255, 80), (px, py), 3)
        pygame.draw.line(screen, (50, 255, 80), (px, py), (int(px + math.cos(state.myAngle) * 10), int(py + math.sin(state.myAngle) * 10)), 2)

        if state.reloading:
            rel_txt = font_hud.render("[ RELOADING... ]", True, (255, 220, 50))
            screen.blit(rel_txt, (cx - rel_txt.get_width() // 2, cy + 30))

        if state.bannerType != 0:
            b_color = (60, 255, 100) if state.bannerType == 1 else (255, 60, 60)
            b_txt = font_banner.render(state.bannerMsg.decode("utf-8", errors="ignore"), True, b_color)
            screen.blit(b_txt, (cx - b_txt.get_width() // 2, cy - 100))

        if admin_unlock_time > 0 and pygame.time.get_ticks() - admin_unlock_time < 3000:
            adm_ban = font_banner.render("ADMIN MODE UNLOCKED! [F1]", True, (255, 200, 40))
            screen.blit(adm_ban, (cx - adm_ban.get_width() // 2, cy - 140))

        if keys[pygame.K_TAB]:
            draw_scoreboard(screen, WIDTH, VIEW_HEIGHT, font_hud, font_nick, nickname, state, enemies, enemy_count)

        if admin_open:
            admin_selected_id, admin_clickables = draw_admin_menu(screen, WIDTH, VIEW_HEIGHT, font_hud, font_nick, nickname, state, enemies, enemy_count, admin_selected_id)

        pygame.draw.rect(screen, (15, 18, 24), (0, VIEW_HEIGHT, WIDTH, HUD_HEIGHT))
        wpn_str = WEAPON_NAMES.get(state.weaponId, "Pistol")
        if state.hasTempAK and state.level < 5:
            wpn_str += " (Event)"
        ammo_str = "RELOADING..." if state.reloading else f"{state.ammo}/{state.maxAmmo}"
        xp_str = f"LVL {state.level} ({state.xp}/{state.nextLevelXp} XP)" if state.level < 7 else f"LVL 7 MAX ({state.xp} XP)"
        god_str = " | [GOD]" if state.godMode else ""
        adm_hint = "  |  [F1] - Админ" if is_admin else ""

        hud_line1 = f"{nickname} | HP: {state.hp} | Armor: {state.armor}/{state.maxArmor} | {wpn_str}: {ammo_str} | {xp_str} | Kills: {state.kills}{god_str}"
        hud_line2 = f"Event: {state.eventMsg.decode('utf-8', errors='ignore')}  |  Online: {state.online}  |  [TAB] - Топ{adm_hint}"

        screen.blit(font_hud.render(hud_line1, True, (255, 255, 255)), (15, VIEW_HEIGHT + 8))
        screen.blit(font_nick.render(hud_line2, True, (255, 220, 70)), (15, VIEW_HEIGHT + 34))

        pygame.display.flip()
        clock.tick(60)

    core.ShutdownGame()
    pygame.quit()

if __name__ == "__main__":
    main()