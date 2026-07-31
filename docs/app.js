const header = document.querySelector('[data-header]');
const navToggle = document.querySelector('.nav-toggle');
const navigation = document.querySelector('.site-nav');

const syncHeader = () => header?.classList.toggle('scrolled', window.scrollY > 20);
syncHeader();
window.addEventListener('scroll', syncHeader, { passive: true });

navToggle?.addEventListener('click', () => {
  const open = navToggle.getAttribute('aria-expanded') !== 'true';
  navToggle.setAttribute('aria-expanded', String(open));
  navigation?.classList.toggle('open', open);
});

navigation?.addEventListener('click', (event) => {
  if (event.target.closest('a')) {
    navigation.classList.remove('open');
    navToggle?.setAttribute('aria-expanded', 'false');
  }
});

document.addEventListener('keydown', (event) => {
  if (event.key === 'Escape') {
    navigation?.classList.remove('open');
    navToggle?.setAttribute('aria-expanded', 'false');
  }
});

const prefersReducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
const revealItems = document.querySelectorAll('.reveal');

if (prefersReducedMotion || !('IntersectionObserver' in window)) {
  revealItems.forEach((item) => item.classList.add('visible'));
} else {
  const revealObserver = new IntersectionObserver((entries, observer) => {
    entries.forEach((entry) => {
      if (entry.isIntersecting) {
        entry.target.classList.add('visible');
        observer.unobserve(entry.target);
      }
    });
  }, { threshold: 0.12 });
  revealItems.forEach((item) => revealObserver.observe(item));
}

// On GitHub Pages, infer the repository URL from the deployed path. Local
// previews keep the profile fallback instead of hard-coding a repository name.
if (location.hostname.endsWith('.github.io')) {
  const owner = location.hostname.split('.')[0];
  const repository = location.pathname.split('/').filter(Boolean)[0];
  if (owner && repository) {
    document.querySelectorAll('[data-repo-link]').forEach((link) => {
      link.href = `https://github.com/${owner}/${repository}`;
    });
    document.querySelectorAll('[data-release-link]').forEach((link) => {
      link.href = `https://github.com/${owner}/${repository}/releases/latest`;
    });
  }
}
