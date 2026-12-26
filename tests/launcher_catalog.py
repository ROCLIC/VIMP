# ROCLIC
"""Exercise discovery controls on a private Windows launcher fixture."""
from launcher_smoke import eventually, send, set_text, user32


def choose(window, identifier, index):
    control = user32.GetDlgItem(window, identifier)
    assert send(control, 0x014E, index) == index
    send(window, 0x0111, (1 << 16) | identifier, control)


def check_catalog(window, control, text, store):
    fixtures = [("Puerto Norte", 0), ("Puerto Sur", 16), ("Puerto Este", 9), ("Ciudad", 12)]
    tokens = []
    for i, (name, count) in enumerate(fixtures):
        token = store.enroll(f"port{i}", name, "127.0.0.1", 31001 + i)
        tokens.append(token)
        if i != 3:
            store.set_metadata(f"port{i}", ("CO", "ES", "CO")[i], [])
        assert store.heartbeat(token, count, 16, True)

    def refresh():
        send(window, 0x0111, 106, control(106))
        eventually(lambda: user32.IsWindowEnabled(control(106)))

    # ROCLIC
    def ports():
        result = []
        for row in range(send(control(108), 0x0146)):
            choose(window, 108, row)
            result.append(int(text(control(102))))
        return result

    refresh()
    assert ports() == [31001, 31002, 31003, 31004]
    set_text(control(124), "CO")
    assert ports() == [31001, 31003]
    choose(window, 118, 2)
    assert ports() == [31003]
    choose(window, 118, 0)
    set_text(control(124), "ES")
    assert ports() == [31002]
    set_text(control(124), "")
    assert ports() == [31001, 31002, 31003, 31004]
    set_text(control(109), "previous")
    choose(window, 108, 0)
    assert send(control(109), 0x000E) == 0 and user32.IsWindowEnabled(control(1))
    set_text(control(110), "puerto")
    for index, expected in [(1, [31001, 31003]), (2, [31002, 31003]), (3, [31003])]:
        choose(window, 118, index)
        assert ports() == expected
    set_text(control(110), "")
    assert ports() == [31003, 31004]
    # Restore every endpoint before checking offline transitions.
    choose(window, 118, 0)
    assert ports() == [31001, 31002, 31003, 31004]
    assert "En línea" in text(control(108))
    assert "12/16" in text(control(108))
    assert store.heartbeat(tokens[-1], 14, 16, True)
    refresh()
    assert "14/16" in text(control(108))
    assert store.heartbeat(tokens[-1], 0, 16, False)
    refresh()
    assert "Sin conexión" in text(control(108)) and "14/16" not in text(control(108))
    assert "ya no aparece" in text(control(105))
    refresh()
    assert ports() == [31001, 31002, 31003]
    assert store.heartbeat(tokens[-1], 5, 16, True)
    refresh()
    assert ports() == [31001, 31002, 31003, 31004]
    assert "En línea" in text(control(108)) and "5/16" in text(control(108))
    for index, language in enumerate(("es", "en", "pt", "fr", "de"), start=1):
        store.set_language("port0", language)
        refresh()
        choose(window, 122, index)
        assert ports() == [31001]
    choose(window, 122, 0)
    assert ports() == [31001, 31002, 31003, 31004]
    for i, category in enumerate(("rp", "sandbox", "racing", "rp")):
        store.set_category(f"port{i}", category)
    refresh()
    for index, expected in [(1, [31001, 31004]), (2, [31003]), (3, [31002])]:
        choose(window, 123, index)
        assert ports() == expected
    choose(window, 123, 1)
    choose(window, 122, 5)
    assert ports() == [31001]
    choose(window, 118, 1)
    assert ports() == [31001]
    choose(window, 118, 3)
    assert not ports()
# ROCLIC
