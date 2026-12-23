"""First floor: landing, secret room, trophies, guests, bathroom, dressing room, his bedroom, the decks outside."""
import bedroom, upstairs, secret


def build(P):
    upstairs.build(P); secret.build(P); bedroom.build(P)
