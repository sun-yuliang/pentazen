'use strict';

const language = document.getElementById('language');
const counterpart = new URL(language.href);

function currentChapter() {
    const target = document.querySelector('main > section:target');
    // A chapter near the footer may not have room to scroll up to the header.
    if (target) {
        const top = target.getBoundingClientRect().top;
        if (top >= 0 && top < window.innerHeight / 2) return target.id;
    }
    if (window.scrollY < 20) return 'top';
    const sections = document.querySelectorAll('main > section');
    let chapter = 'top';
    const atEnd = window.innerHeight + window.scrollY >= document.body.scrollHeight - 2;
    for (const section of sections) {
        if (section.getBoundingClientRect().top <= 150 || atEnd) chapter = section.id;
    }
    return chapter;
}

function syncLanguageLink() {
    const chapter = currentChapter();
    counterpart.hash = chapter === 'top' ? '' : chapter;
    language.href = counterpart.href;
}

const initial = new URLSearchParams(location.search);
for (const diagram of document.querySelectorAll('[data-control]')) {
    const key = diagram.dataset.control;
    const buttons = diagram.querySelectorAll('button[data-state]');
    const views = diagram.querySelectorAll('[data-show]');
    const fallback = diagram.querySelector('[aria-pressed=true]').dataset.state;

    function select(state) {
        diagram.dataset.selected = state;
        for (const button of buttons) {
            button.setAttribute('aria-pressed', button.dataset.state === state);
        }
        for (const view of views) {
            view.toggleAttribute('data-off', !view.dataset.show.split(' ').includes(state));
        }
        if (state === fallback) counterpart.searchParams.delete(key);
        else counterpart.searchParams.set(key, state);
        syncLanguageLink();
    }

    for (const button of buttons) {
        button.addEventListener('click', () => select(button.dataset.state));
    }
    const requested = initial.get(key);
    select(Array.from(buttons).some(button => button.dataset.state === requested) ? requested : fallback);
    diagram.classList.add('interactive');
}

for (const event of ['focus', 'pointerenter', 'click']) {
    language.addEventListener(event, syncLanguageLink);
}
