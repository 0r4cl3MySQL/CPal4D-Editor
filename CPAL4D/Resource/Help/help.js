if ('scrollRestoration' in history) {
    history.scrollRestoration = 'manual';
}

window.showSection = function (id) {
    const sections = document.querySelectorAll('section[data-sec]');
    if (!sections.length) return;

    let targetEl = null;
    let activeSecId = id;

    if (id && id !== 'all') {
        const directSec = Array.from(sections).find(s => s.id === id);
        if (!directSec) {
            const inner = document.getElementById(id);
            const parentSec = inner ? inner.closest('section[data-sec]') : null;
            if (parentSec) {
                targetEl = inner;
                activeSecId = parentSec.id;
            }
        }
    }

    const showAll = (!activeSecId || activeSecId === 'all');
    sections.forEach(s => {
        s.style.display = (showAll || s.id === activeSecId) ? '' : 'none';
    });

    document.querySelectorAll('.toc a').forEach(a => {
        const hrefId = (a.getAttribute('href') || '').replace('#', '');
        const isAllLink = (!hrefId || hrefId === 'all');
        a.classList.toggle('active', (showAll && isAllLink) || (!showAll && hrefId === activeSecId));
    });

    const applyScroll = () => {
        if (targetEl) {
            targetEl.scrollIntoView({ behavior: 'auto', block: 'start' });
        } else {
            window.scrollTo(0, 0);
        }
    };

    applyScroll();
    requestAnimationFrame(applyScroll);
    setTimeout(applyScroll, 0);
};

window.addEventListener('DOMContentLoaded', () => {
    window.showSection(location.hash.replace('#', ''));
});

window.addEventListener('load', () => {
    const id = location.hash.replace('#', '');
    const inner = id ? document.getElementById(id) : null;
    if (inner && !inner.matches('section[data-sec]')) {
        inner.scrollIntoView({ behavior: 'auto', block: 'start' });
    } else {
        window.scrollTo(0, 0);
    }
});

window.addEventListener('hashchange', () => {
    window.showSection(location.hash.replace('#', ''));
});

// Global Click-to-Enlarge Lightbox for .figure images
window.addEventListener('DOMContentLoaded', () => {
    const imgs = document.querySelectorAll('.figure img');
    if (!imgs.length) return;

    const lb = document.createElement('div');
    lb.id = 'img-lightbox';
    lb.innerHTML = '<img src="" alt=""><div class="lb-caption"></div>';
    document.body.appendChild(lb);

    const lbImg = lb.querySelector('img');
    const lbCap = lb.querySelector('.lb-caption');

    const closeLightbox = () => lb.classList.remove('open');

    imgs.forEach(img => {
        img.addEventListener('click', () => {
            lbImg.src = img.src;
            lbImg.alt = img.alt || '';
            const fig = img.closest('.figure');
            const cap = fig ? fig.querySelector('figcaption') : null;
            lbCap.textContent = cap ? cap.textContent : (img.alt || '');
            lb.classList.add('open');
        });
    });

    lb.addEventListener('click', closeLightbox);
    window.addEventListener('keydown', e => {
        if (e.key === 'Escape' && lb.classList.contains('open')) {
            closeLightbox();
        }
    });
});