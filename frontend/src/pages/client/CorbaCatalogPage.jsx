import { useEffect, useState } from 'react'
import { useSearchParams } from 'react-router-dom'
import Button from '../../components/ui/Button'
import Input from '../../components/ui/Input'
import LoadingState from '../../components/ui/LoadingState'
import { getCorbaProducts } from '../../services/api'

function formatPrice(price) {
  return `${new Intl.NumberFormat('fr-DZ').format(price)} DA`
}

function updateSearchParams(current, query) {
  const next = new URLSearchParams(current)
  const normalizedQuery = query.trim()

  if (normalizedQuery) {
    next.set('q', normalizedQuery)
  } else {
    next.delete('q')
  }

  return next
}

function ProductCard({ product }) {
  return (
    <article className="design-lift flex h-full flex-col rounded-2xl border border-[#E6E1D8] bg-white p-4 shadow-sm">
      <div className="flex items-center justify-between gap-3">
        <span className="rounded-full bg-gradient-to-br from-[#FFD400] to-[#FF9F1C] px-3 py-1 text-xs font-bold text-[#111111]">
          Produit #{product.id}
        </span>
        <span className={`inline-flex items-center gap-2 text-sm font-semibold ${product.inStock ? 'text-[#287A4B]' : 'text-[#C8141B]'}`}>
          <span className={`h-2.5 w-2.5 rounded-full ${product.inStock ? 'bg-[#3aa86b]' : 'bg-[#e2574d]'}`} />
          {product.inStock ? 'En stock' : 'Rupture'}
        </span>
      </div>

      <h2 className="mt-4 text-lg font-extrabold leading-tight text-[#111111]">
        {product.name}
      </h2>
      <p className="mt-2 break-all text-xs text-[#7A7A7A]">{product.slug}</p>
      <p className="mt-4 text-lg font-extrabold text-[#C8141B]">{formatPrice(product.price)}</p>

      <dl className="mt-4 grid gap-2 border-t border-[#E6E1D8] pt-3 text-sm sm:grid-cols-2">
        <div>
          <dt className="font-semibold text-[#5B5B5B]">Catégorie</dt>
          <dd className="mt-0.5 text-[#111111]">{product.categoryName}</dd>
        </div>
        <div>
          <dt className="font-semibold text-[#5B5B5B]">Marque</dt>
          <dd className="mt-0.5 text-[#111111]">{product.brandName}</dd>
        </div>
      </dl>
    </article>
  )
}

export default function CorbaCatalogPage() {
  const [searchParams, setSearchParams] = useSearchParams()
  const query = searchParams.get('q') ?? ''
  const [retryCount, setRetryCount] = useState(0)
  const [result, setResult] = useState({
    requestKey: null,
    status: 'loading',
    products: [],
    total: 0,
    error: null,
  })
  const requestKey = `${query}:${retryCount}`
  const isLoading = result.requestKey !== requestKey

  useEffect(() => {
    let isCurrent = true
    const timeout = window.setTimeout(() => {
      getCorbaProducts(query)
        .then(({ products, total }) => {
          if (isCurrent) {
            setResult({ requestKey, status: 'success', products, total, error: null })
          }
        })
        .catch((error) => {
          if (isCurrent) {
            setResult({ requestKey, status: 'error', products: [], total: 0, error })
          }
        })
    }, 200)

    return () => {
      isCurrent = false
      window.clearTimeout(timeout)
    }
  }, [query, requestKey])

  function handleSearchChange(event) {
    setSearchParams(
      (current) => updateSearchParams(current, event.target.value),
      { replace: true },
    )
  }

  return (
    <div className="design-rise space-y-8 py-2">
      <section className="design-gradient-shift relative isolate overflow-hidden rounded-3xl bg-gradient-to-r from-[#C8141B] via-[#D71920] to-[#F0561E] p-4 text-white shadow-sm sm:p-5">
        <div aria-hidden="true" className="pointer-events-none absolute -right-10 -top-14 h-60 w-60 rounded-full bg-white/15" />
        <div className="relative">
          <div className="mb-1 text-sm text-white/80">Accueil · Démonstration CORBA</div>
          <h1 className="text-2xl font-extrabold text-white sm:text-3xl">Catalogue via CORBA</h1>
          <p className="mt-1 max-w-2xl text-sm text-white/90 sm:text-base">
            Cette page reçoit les produits par HTTP depuis la passerelle, qui appelle le serveur CORBA Java.
          </p>
          <p className="mt-3 inline-flex rounded-full border border-white/25 bg-black/10 px-3 py-1 text-xs font-semibold text-white">
            React → passerelle HTTP → CORBA/IIOP → serveur Java
          </p>
        </div>
      </section>

      <section aria-label="Recherche dans le catalogue CORBA" className="rounded-2xl border border-[#E6E1D8] bg-white p-4 shadow-sm sm:p-5">
        <form role="search" onSubmit={(event) => event.preventDefault()} className="flex flex-col gap-3 sm:flex-row sm:items-end">
          <Input
            id="corba-catalog-search"
            label="Rechercher un produit par son nom"
            type="search"
            placeholder="Ex. règle"
            value={query}
            onChange={handleSearchChange}
            className="min-h-[46px] min-w-0 rounded-[10px] border-[#E6E1D8] px-3 text-[#111111] placeholder:text-[#7A7A7A] focus:border-[#D71920] focus:ring-2 focus:ring-[#FFD400]/60"
            containerClassName="min-w-0 flex-1"
          />
          {query && (
            <Button
              variant="stationerySecondary"
              onClick={() => setSearchParams((current) => updateSearchParams(current, ''))}
              className="self-start sm:shrink-0 sm:self-auto"
            >
              Effacer
            </Button>
          )}
        </form>
        <div aria-live="polite" className="mt-4 text-sm font-medium text-[#5B5B5B]">
          {isLoading
            ? 'Interrogation du service CORBA...'
            : result.status === 'success'
              ? `${result.total} produit${result.total === 1 ? '' : 's'}`
              : 'Résultats du catalogue'}
        </div>
      </section>

      {isLoading ? (
        <LoadingState message="Chargement des produits via CORBA..." />
      ) : result.status === 'error' ? (
        <div role="alert" className="rounded-2xl border border-[#E6E1D8] bg-white p-5 text-center shadow-sm sm:p-8">
          <h2 className="text-xl font-extrabold text-[#C8141B]">Le service CORBA est indisponible</h2>
          <p className="mt-3 break-words text-[#5B5B5B]">{result.error.message}</p>
          <Button
            variant="stationeryPrimary"
            onClick={() => setRetryCount((count) => count + 1)}
            className="mt-5"
          >
            Réessayer
          </Button>
        </div>
      ) : result.products.length > 0 ? (
        <section aria-label="Produits obtenus via CORBA">
          <div className="grid gap-5 sm:grid-cols-2 2xl:grid-cols-3">
            {result.products.map((product) => (
              <ProductCard key={product.id} product={product} />
            ))}
          </div>
        </section>
      ) : (
        <div className="rounded-2xl border border-[#E6E1D8] bg-white p-8 text-center shadow-sm">
          <h2 className="text-xl font-extrabold text-[#111111]">Aucun produit trouvé</h2>
          <p className="mt-2 text-sm text-[#5B5B5B]">Essayez une autre recherche.</p>
        </div>
      )}

      <p className="text-xs leading-5 text-[#7A7A7A]">
        Cette démonstration est en lecture seule. Les images ne font pas partie des données exposées par le contrat IDL.
      </p>
    </div>
  )
}
