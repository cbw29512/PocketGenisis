"""Versioned D100 fictional folklore text catalogs."""

ANIMALS = tuple("""rabbit|fox|badger|otter|beaver|squirrel|hedgehog|deer|elk|moose
wolf|coyote|bear|lynx|bobcat|raccoon|skunk|weasel|stoat|marten
bison|buffalo|goat|sheep|horse|donkey|mule|cow|pig|boar
camel|llama|alpaca|zebra|giraffe|elephant|rhinoceros|hippopotamus|antelope|gazelle
lion|tiger|leopard|cheetah|jaguar|puma|hyena|meerkat|mongoose|pangolin
owl|eagle|hawk|falcon|raven|crow|magpie|sparrow|robin|woodpecker
duck|goose|swan|heron|crane|stork|pelican|gull|puffin|penguin
parrot|toucan|peacock|turkey|pheasant|quail|ostrich|emu|kiwi|flamingo
frog|toad|turtle|tortoise|lizard|gecko|iguana|chameleon|snake|salamander
crab|lobster|octopus|squid|seal|walrus|dolphin|whale|shark|salmon""".replace("\n", "|").split("|"))

# The places and incidents are imaginary combinations, not tile references.
LOCATIONS = tuple(f"{a} {b}" for a in (
    "moonlit", "misty", "windy", "quiet", "sunlit", "shady", "distant",
    "rocky", "hidden", "rainy") for b in (
    "meadow", "riverbank", "hill", "grove", "valley", "shore",
    "cave", "clearing", "ridge", "pond"))
INCIDENTS = tuple("""held a debate with its own shadow|
declared itself keeper of the clouds|
challenged a pebble to a staring contest|
tried to teach the wind a song|
announced that stones could dance|
attempted to count every raindrop|
insisted that the moon owed it a favor|
organized a parade of imaginary friends|
claimed to have invented a new color|
gave a speech to an audience of leaves|
demanded an apology from the wind|
tried to teach a puddle to whistle|
appointed a mushroom as its adviser|
mistook an echo for a rival|
entered a race against a stationary rock|
declared itself emperor of Tuesdays|
attempted to fold a cloud in half|
held a funeral for a broken twig|
challenged thunder to a singing contest|
accused its footprints of following it|
tried to persuade a hill to move|
invented a language consisting entirely of yawns|
mistook a falling leaf for a royal invitation|
held a banquet for invisible guests|
attempted to borrow a cup of moonlight|
tried to explain gravity to a feather|
declared a holiday in honor of naps|
challenged a reflection to a duel|
attempted to teach a stone to swim|
appointed itself inspector of puddles|
tried to auction an imaginary mountain|
declared its tail a separate kingdom|
attempted to deliver a message to the sun|
organized a choir of silent pebbles|
mistook a rainbow for a misplaced scarf|
claimed a cloud was wearing its hat|
tried to measure the distance to yesterday|
challenged a fern to an argument|
announced a contest for the best imaginary sandwich|
held a meeting to discuss the weather with the weather|
tried to bottle the sound of silence|
declared a branch the winner of a beauty contest|
attempted to hide from its own reflection|
tried to teach a leaf to march|
claimed to have discovered the edge of a circle|
held a trial for an uncooperative acorn|
insisted its shadow was a famous poet|
attempted to persuade a rainbow to turn around|
gave itself a medal for exceptional napping|
declared a puddle the world's smallest ocean|
tried to negotiate a treaty with a breeze|
held a naming ceremony for an unnamed rock|
attempted to balance yesterday on its head|
declared the stars to be lost buttons|
mistook a patch of moss for a royal carpet|
tried to teach fog to draw a map|
announced that every pebble needed a birthday|
organized an orchestra without instruments|
claimed to be the inventor of standing still|
challenged a cloud to a game of hide and seek|
tried to interview the horizon|
appointed a blade of grass as its bodyguard|
attempted to collect the colors of sunset in a basket|
held a contest to find the loudest silence|
declared a fallen leaf an official document|
tried to convince a tree to tell a joke|
claimed a stone had stolen its best idea|
attempted to send a letter to last winter|
organized a ceremony for the arrival of nothing|
mistook its sneeze for a secret password|
tried to build a staircase to the moon|
declared the afternoon a suspicious invention|
announced a new sport based entirely on sitting|
held an election for the mayor of a pebble|
attempted to sell a cloud a raincoat|
insisted the horizon was hiding something|
tried to borrow a shadow from a rock|
organized a treasure hunt for an imaginary spoon|
claimed to have taught the stars to blink|
declared a stick its personal historian|
challenged a sunset to a staring contest|
attempted to translate the sound of a falling leaf|
gave a lecture on the proper way to daydream|
tried to persuade the moon to take a vacation|
held a debate about whether circles had corners|
announced a prize for the best invisible painting|
mistook a gust of wind for a standing ovation|
tried to teach a seed to tell stories|
declared a pile of dust a magnificent palace|
organized a parade in honor of a missing sock|
claimed the ability to predict yesterday|
attempted to teach a shadow to dance|
gave a formal apology to a crooked twig|
held a tournament for imaginary champions|
tried to count the corners of a cloud|
declared a breeze guilty of excessive wandering|
announced the discovery of an invisible island|
attempted to train a raindrop to stand still|
appointed itself ambassador to the stars|
challenged the concept of bedtime to a debate""".replace("\n", "").split("|"))
