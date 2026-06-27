from __future__ import annotations

import csv
import math
import re
from collections import Counter, defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DATASET = ROOT / "data" / "ai_intents.csv"
STOP_WORDS = {
    "a",
    "an",
    "and",
    "are",
    "can",
    "could",
    "for",
    "i",
    "is",
    "it",
    "me",
    "my",
    "of",
    "on",
    "please",
    "the",
    "to",
    "you",
}


def tokenize(text: str) -> list[str]:
    return [token for token in re.findall(r"[a-z0-9]+", text.lower()) if token not in STOP_WORDS]


def load_examples() -> list[tuple[str, str]]:
    examples: list[tuple[str, str]] = []
    with DATASET.open(newline="", encoding="utf-8") as file:
        for row in csv.reader(file, delimiter="|"):
            if not row or row[0].startswith("#") or len(row) < 3:
                continue
            label, _template, phrase = row[:3]
            examples.append((label.strip(), phrase.strip()))
    return examples


def train(examples: list[tuple[str, str]]):
    label_counts = Counter(label for label, _phrase in examples)
    token_counts: dict[str, Counter[str]] = defaultdict(Counter)
    token_totals = Counter()
    vocabulary = set()

    for label, phrase in examples:
        for token in tokenize(phrase):
            token_counts[label][token] += 1
            token_totals[label] += 1
            vocabulary.add(token)

    return label_counts, token_counts, token_totals, vocabulary


def heuristic_predict(phrase: str) -> str | None:
    text = phrase.lower()

    def has(value: str) -> bool:
        return value in text

    def has_word(value: str) -> bool:
        return re.search(rf"\b{re.escape(value)}\b", text) is not None

    if has("help") or has("commands") or has("features") or has("can you do"):
        return "HELP"
    if has("exit") or has("quit") or has("close program") or has("goodbye"):
        return "EXIT_APP"
    if re.search(r"-?\d+(?:\.\d+)?\s*[+\-*/]\s*-?\d+(?:\.\d+)?", text) and (
        has("calculate") or has("solve") or has("compute") or has("what is")
    ):
        return "CALCULATE"
    if has_word("reminders") and (
        has("show") or has("display") or has("list") or has("pending") or has("what") or has("have")
    ):
        return "SHOW_REMINDERS"
    if has_word("reminder") and (has("show") or has("display") or has("list") or has("pending")):
        return "SHOW_REMINDERS"
    if has_word("notes") and (has("show") or has("display") or has("read") or has("list") or has("saved")):
        return "SHOW_NOTES"
    if (has_word("search") or has_word("find") or has("look up")) and (
        has_word("notes") or has_word("memory") or has_word("local") or has_word("jarvis")
    ):
        return "SMART_SEARCH"
    if (has_word("apps") or has_word("app") or has_word("applications") or has_word("programs")) and (
        has_word("find") or has_word("search") or has_word("list") or has_word("show")
    ):
        return "APP_SEARCH"
    if has("remind me") or has("set a reminder") or has("notify") or has("schedule reminder"):
        return "ADD_REMINDER"
    if (
        has(".com")
        or has(".org")
        or has(".in")
        or has("website")
        or has("site")
        or has("visit")
        or has("go to")
    ) and (has_word("open") or has_word("launch") or has_word("visit") or has("go to")):
        return "OPEN_SITE"
    if has("youtube") or has_word("watch") or has_word("video") or has_word("play"):
        return "YOUTUBE_SEARCH"
    if has("wikipedia") or has_word("wiki") or has_word("article"):
        return "WIKIPEDIA_SEARCH"
    if has("battery") or has("charging") or has("power status"):
        return "BATTERY_STATUS"
    if has_word("system") or has_word("processor") or has_word("ram") or has("computer specification"):
        return "SYSTEM_INFO"
    if (has_word("note") or has_word("notes")) and (
        has_word("take") or has_word("save") or has_word("write") or has_word("capture")
    ):
        return "TAKE_NOTE"
    if has("write this down"):
        return "TAKE_NOTE"
    if has_word("time") or has_word("clock"):
        return "SHOW_TIME"
    if has_word("date") or has("today"):
        return "SHOW_DATE"
    if has_word("open") or has_word("launch") or has_word("start") or has_word("run"):
        return "OPEN_APP"
    if has("google") or has_word("search") or has_word("find") or has("look up"):
        return "GOOGLE_SEARCH"

    return None


def predict(phrase: str, examples: list[tuple[str, str]]) -> str:
    heuristic_label = heuristic_predict(phrase)
    if heuristic_label:
        return heuristic_label

    label_counts, token_counts, token_totals, vocabulary = train(examples)
    tokens = tokenize(phrase)
    vocab_size = max(len(vocabulary), 1)
    total_examples = len(examples)

    best_label = ""
    best_score = -math.inf

    for label, label_count in label_counts.items():
        score = math.log(label_count / total_examples)
        for token in tokens:
            count = token_counts[label][token]
            score += math.log((count + 1) / (token_totals[label] + vocab_size))
        if score > best_score:
            best_label = label
            best_score = score

    return best_label


def main() -> None:
    examples = load_examples()
    if len(examples) < 2:
        raise SystemExit("Need at least two examples to evaluate the model.")

    correct = 0
    mistakes: list[tuple[str, str, str]] = []

    for index, (expected_label, phrase) in enumerate(examples):
        training = examples[:index] + examples[index + 1 :]
        predicted_label = predict(phrase, training)
        if predicted_label == expected_label:
            correct += 1
        else:
            mistakes.append((phrase, expected_label, predicted_label))

    accuracy = correct / len(examples)
    print(f"Examples: {len(examples)}")
    print(f"Leave-one-out accuracy: {accuracy:.1%}")

    if mistakes:
        print("\nMisclassifications:")
        for phrase, expected, predicted in mistakes[:10]:
            print(f"- {phrase!r}: expected {expected}, predicted {predicted}")


if __name__ == "__main__":
    main()
