// Keep bookmarks such as /#install and /hardware/#assemble working on the new domain.
const destination = new URL(document.querySelector('link[rel="canonical"]').href);
destination.search = window.location.search;
if (window.location.hash) destination.hash = window.location.hash;
window.location.replace(destination.href);
