<script setup>
import { computed, onMounted, ref } from 'vue'
import { data } from '../models.data.mjs'
import { fetchModels } from '../spaces.mjs'

const rowCount = 7

const models = ref(data)
// The cards move only once the page is interactive, since the button that stops them needs it
const mounted = ref(false)
const paused = ref(false)

// Too few cards would not fill the width of a row, and would show their copies side by side
const moving = computed(() => mounted.value && models.value.length >= rowCount * 6)

// The models are dealt out to the rows in turn, so that each row spans the alphabet
const rows = computed(() =>
  Array.from({ length: rowCount }, (_, row) =>
    models.value.filter((_, index) => index % rowCount === row)
  )
)

onMounted(async () => {
  mounted.value = true

  try {
    const current = await fetchModels()
    if (current.length) models.value = current
  } catch {
    // The list from when the site was built stays
  }
})

// A browser leaves a focused card that is partly in view where it is, cut off at the edge
function revealCard({ target }) {
  if (target.matches(':focus-visible')) target.scrollIntoView({ block: 'nearest', inline: 'nearest' })
}

// Keyboard focus scrolls a row to the focused card, which has to be undone for it to loop again
function resetScroll(event) {
  if (!event.currentTarget.contains(event.relatedTarget)) event.currentTarget.scrollLeft = 0
}
</script>

<template>
  <section v-if="models.length" class="showcase" aria-labelledby="showcase-heading">
    <div class="header">
      <h2 id="showcase-heading">{{ models.length }} models on Hugging Face, ready in HARP</h2>
      <button v-if="moving" type="button" class="pause" @click="paused = !paused">
        {{ paused ? 'Play animation' : 'Pause animation' }}
      </button>
    </div>

    <a class="skip vp-raw" href="#after-showcase">Skip the list of models</a>

    <div class="rows" :class="{ moving, paused }">
      <div v-for="(row, index) in rows" :key="index" class="row" @focusin="revealCard" @focusout="resetScroll">
        <div class="track" :style="{ '--duration': `${row.length * 8}s` }">
          <!-- The second copy makes the loop seamless, and is skipped by screen
               readers and the Tab key, but can still be clicked -->
          <ul
            v-for="copy in moving ? 2 : 1"
            :key="copy"
            :class="{ copy: copy === 2 }"
            :aria-hidden="copy === 2 ? 'true' : undefined"
          >
            <li v-for="model in row" :key="model.id">
              <a
                :href="`https://huggingface.co/spaces/${model.id}`"
                :tabindex="copy === 2 ? -1 : undefined"
              >
                <span class="emoji" aria-hidden="true">{{ model.emoji }}</span>
                <span class="name">{{ model.name }}</span>
                <span class="description">{{ model.description }}</span>
              </a>
            </li>
          </ul>
        </div>
      </div>
    </div>

    <span id="after-showcase" tabindex="-1"></span>
  </section>
</template>

<style scoped>
.showcase {
  margin: 48px auto 0;
  padding: 0 24px;
}

/* The same edges as the feature cards above */
@media (min-width: 640px) {
  .showcase {
    padding: 0 48px;
  }
}

@media (min-width: 960px) {
  .showcase {
    max-width: 1280px;
    padding: 0 64px;
  }
}

.header {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  justify-content: space-between;
  gap: 8px 16px;
}

h2 {
  font-size: 20px;
  font-weight: 600;
}

.pause {
  padding: 4px 12px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 16px;
  color: var(--vp-c-text-2);
  font-size: 13px;
}

.skip {
  position: absolute;
  width: 1px;
  height: 1px;
  overflow: hidden;
  clip-path: inset(50%);
}

.skip:focus {
  position: static;
  width: auto;
  height: auto;
  clip-path: none;
  color: var(--vp-c-brand-1);
}

/* Without movement, each row is scrolled by hand */
.row {
  overflow-x: auto;
  padding: 6px 0;
}

.track {
  display: flex;
  width: max-content;
}

ul {
  display: flex;
  gap: 12px;
  padding-right: 12px;
}

li {
  width: 240px;
}

li a {
  display: grid;
  grid-template-columns: auto 1fr;
  align-content: start;
  gap: 4px 8px;
  height: 100%;
  padding: 12px 16px;
  border: 1px solid var(--vp-c-bg-soft);
  border-radius: 12px;
  background: var(--vp-c-bg-soft);
}

li a:hover {
  border-color: var(--vp-c-brand-1);
}

li a:focus-visible {
  outline: 2px solid var(--vp-c-brand-1);
  outline-offset: -2px;
}

.name {
  overflow: hidden;
  font-weight: 600;
  white-space: nowrap;
  text-overflow: ellipsis;
}

.description {
  grid-column: 1 / -1;
  display: -webkit-box;
  min-height: 40px;
  overflow: hidden;
  color: var(--vp-c-text-2);
  font-size: 13px;
  line-height: 20px;
  -webkit-box-orient: vertical;
  -webkit-line-clamp: 2;
}

.moving .row {
  overflow: hidden;
}

.moving .track {
  animation: drift var(--duration) linear infinite;
}

.moving .row:nth-child(even) .track {
  animation-direction: reverse;
}

.moving.paused .track,
.moving .row:hover .track {
  animation-play-state: paused;
}

/* A card reached with the keyboard has to stay in view, so its row stops and scrolls */
.moving .row:has(:focus-visible) {
  overflow-x: auto;
}

.moving .row:has(:focus-visible) .track {
  animation: none;
}

.moving .row:has(:focus-visible) .copy {
  visibility: hidden;
}

@keyframes drift {
  to {
    transform: translateX(-50%);
  }
}

/* A still grid of every model, for those who ask for less motion */
@media (prefers-reduced-motion: reduce) {
  .rows {
    max-height: min(760px, 70vh);
    overflow-y: auto;
  }

  .rows .row {
    overflow: visible;
  }

  .rows .track {
    width: auto;
    animation: none;
  }

  .rows ul {
    flex: 1;
    flex-wrap: wrap;
    padding-right: 0;
  }

  .rows .copy,
  .pause {
    display: none;
  }
}
</style>
